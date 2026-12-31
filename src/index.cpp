#include "datara/index.h"

#include <algorithm>
#include <cstddef>
#include <limits>

namespace datara {

void LogIndex::build(const LogStorage& storage) {
    serviceIndex_.clear();
    levelIndex_.clear();
    latencyIndex_.clear();
    tsIndex_.clear();

    const auto& records = storage.all();
    for (std::size_t row = 0; row < records.size(); ++row) {
        const auto& record = records[row];
        serviceIndex_[record.service].push_back(row);
        levelIndex_[record.level].push_back(row);
        latencyIndex_.push_back({record.latency, row});
        tsIndex_.push_back({record.ts, row});
    }

    std::sort(latencyIndex_.begin(), latencyIndex_.end());
    std::sort(tsIndex_.begin(), tsIndex_.end());
}

std::vector<std::size_t> LogIndex::serviceEquals(const std::string& value) const {
    const auto found = serviceIndex_.find(value);
    return found == serviceIndex_.end() ? std::vector<std::size_t>{} : found->second;
}

std::vector<std::size_t> LogIndex::levelEquals(const std::string& value) const {
    const auto found = levelIndex_.find(value);
    return found == levelIndex_.end() ? std::vector<std::size_t>{} : found->second;
}

std::vector<std::size_t> LogIndex::latencyGreaterThan(long long value) const {
    const auto first = std::upper_bound(
        latencyIndex_.begin(), latencyIndex_.end(),
        std::pair<long long, std::size_t>{value, std::numeric_limits<std::size_t>::max()});

    std::vector<std::size_t> rows;
    for (auto current = first; current != latencyIndex_.end(); ++current) {
        rows.push_back(current->second);
    }

    std::sort(rows.begin(), rows.end());
    return rows;
}

std::vector<std::size_t> LogIndex::latencyLessThan(long long value) const {
    const auto last = std::lower_bound(
        latencyIndex_.begin(), latencyIndex_.end(),
        std::pair<long long, std::size_t>{value, std::numeric_limits<std::size_t>::min()});

    std::vector<std::size_t> rows;
    for (auto current = latencyIndex_.begin(); current != last; ++current) {
        rows.push_back(current->second);
    }

    std::sort(rows.begin(), rows.end());
    return rows;
}

std::vector<std::size_t> LogIndex::tsGreaterThan(long long value) const {
    const auto first = std::upper_bound(
        tsIndex_.begin(), tsIndex_.end(),
        std::pair<long long, std::size_t>{value, std::numeric_limits<std::size_t>::max()});

    std::vector<std::size_t> rows;
    for (auto current = first; current != tsIndex_.end(); ++current) {
        rows.push_back(current->second);
    }

    std::sort(rows.begin(), rows.end());
    return rows;
}

std::vector<std::size_t> LogIndex::tsLessThan(long long value) const {
    const auto last = std::lower_bound(
        tsIndex_.begin(), tsIndex_.end(),
        std::pair<long long, std::size_t>{value, std::numeric_limits<std::size_t>::min()});

    std::vector<std::size_t> rows;
    for (auto current = tsIndex_.begin(); current != last; ++current) {
        rows.push_back(current->second);
    }

    std::sort(rows.begin(), rows.end());
    return rows;
}

}  // namespace datara
