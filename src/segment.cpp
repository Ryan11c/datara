#include "datara/segment.h"

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <exception>
#include <thread>
#include <utility>

namespace datara {

namespace {
std::pair<long long, long long> timestampBounds(const std::vector<Condition>& conditions) {
    long long lower = std::numeric_limits<long long>::min();
    long long upper = std::numeric_limits<long long>::max();

    for (const auto& condition : conditions) {
        if (condition.field != "ts") {
            continue;
        }

        const long long value = std::stoll(condition.value);
        if (condition.op == Operator::GreaterThan) {
            lower = std::max(lower, value);
        } else if (condition.op == Operator::LessThan) {
            upper = std::min(upper, value);
        }
    }

    return {lower, upper};
}

bool segmentOverlaps(const Segment& segment, long long lowerTs, long long upperTs) {
    return segment.maxTs > lowerTs && segment.minTs < upperTs;
}
}  // namespace

std::vector<Segment> buildSegments(const std::vector<LogRecord>& records, int segmentSize) {
    std::vector<Segment> segments;
    if (records.empty()) {
        return segments;
    }

    const size_t safeSegmentSize = static_cast<size_t>(std::max(1, segmentSize));
    for (size_t start = 0; start < records.size(); start += safeSegmentSize) {
        const size_t end = std::min(records.size(), start + safeSegmentSize);
        Segment segment;
        for (size_t i = start; i < end; ++i) {
            segment.minTs = std::min(segment.minTs, records[i].ts);
            segment.maxTs = std::max(segment.maxTs, records[i].ts);
            segment.storage.add(records[i]);
        }
        segment.index.build(segment.storage);
        segments.push_back(std::move(segment));
    }

    return segments;
}

QueryResult executeSegmentedIndexed(const std::vector<Segment>& segments,
                                    const std::vector<Condition>& conditions,
                                    const QueryOptions& options, int& searchedSegments) {
    const auto started = std::chrono::steady_clock::now();
    const auto [lowerTs, upperTs] = timestampBounds(conditions);
    std::vector<const Segment*> searchableSegments;

    searchedSegments = 0;
    for (const auto& segment : segments) {
        if (!segmentOverlaps(segment, lowerTs, upperTs)) {
            continue;
        }

        ++searchedSegments;
        searchableSegments.push_back(&segment);
    }

    std::vector<QueryResult> partials(searchableSegments.size());
    std::vector<std::exception_ptr> errors(searchableSegments.size());
    std::vector<std::thread> threads;
    threads.reserve(searchableSegments.size());

    for (size_t i = 0; i < searchableSegments.size(); ++i) {
        threads.emplace_back([&, i]() {
            try {
                const Segment& segment = *searchableSegments[i];
                QueryOptions segmentOptions = options;
                segmentOptions.limit = std::numeric_limits<int>::max();
                partials[i] =
                    executeIndexed(segment.storage, segment.index, conditions, segmentOptions);
            } catch (...) {
                errors[i] = std::current_exception();
            }
        });
    }

    QueryResult combined;
    combined.page = std::max(1, options.page);
    combined.limit = std::max(1, options.limit);
    combined.aggregate = options.aggregate;

    for (auto& thread : threads) {
        thread.join();
    }

    for (auto& error : errors) {
        if (error) {
            std::rethrow_exception(error);
        }
    }

    for (auto& partial : partials) {
        combined.total += partial.total;
        combined.records.insert(combined.records.end(), partial.records.begin(),
                                partial.records.end());
    }

    std::sort(combined.records.begin(), combined.records.end(),
              [](const auto& left, const auto& right) { return left.id < right.id; });

    const size_t start =
        static_cast<size_t>(combined.page - 1) * static_cast<size_t>(combined.limit);
    if (start < combined.records.size()) {
        const size_t end =
            std::min(combined.records.size(), start + static_cast<size_t>(combined.limit));
        const auto first = combined.records.begin();
        combined.records = std::vector<LogRecord>(first + static_cast<std::ptrdiff_t>(start),
                                                  first + static_cast<std::ptrdiff_t>(end));
    } else {
        combined.records.clear();
    }

    const auto ended = std::chrono::steady_clock::now();
    combined.tookMs =
        std::chrono::duration_cast<std::chrono::milliseconds>(ended - started).count();
    return combined;
}

}  // namespace datara
