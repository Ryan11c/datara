#include "datara/segment.h"

#include <gtest/gtest.h>

#include <stdexcept>
#include <string>

#include "datara/synthetic.h"

namespace datara {
namespace {

TEST(SegmentTest, SkipsSegmentsOutsideTheTimeRange) {
    const auto records = generateLogs(1'000);
    const auto segments = buildSegments(records, 100);
    ASSERT_EQ(segments.size(), 10u);

    int searched = 0;
    const auto result =
        executeSegmentedIndexed(segments, parseQuery("ts > 1713900950"), QueryOptions{}, searched);
    EXPECT_EQ(searched, 1);
    EXPECT_EQ(result.total, 50u);
    ASSERT_FALSE(result.records.empty());
    EXPECT_EQ(result.records.front().id, 951);
}

TEST(SegmentTest, RejectsInvalidTimestamp) {
    const auto segments = buildSegments(generateLogs(10), 5);
    int searched = 0;
    EXPECT_THROW(
        executeSegmentedIndexed(segments, parseQuery("ts > 100abc"), QueryOptions{}, searched),
        std::runtime_error);
}

TEST(SegmentTest, AggregatesAcrossSegments) {
    const auto records = generateLogs(1'000);
    LogStorage storage;
    for (const auto& record : records) {
        storage.add(record);
    }
    const auto segments = buildSegments(records, 100);
    const auto conditions = parseQuery("latency > 200");

    for (const std::string aggregate : {"count", "count_by_service", "avg_latency_by_service"}) {
        SCOPED_TRACE(aggregate);
        QueryOptions options;
        options.aggregate = aggregate;
        int searched = 0;
        const auto result = executeSegmentedIndexed(segments, conditions, options, searched);
        EXPECT_FALSE(result.groups.empty());
        EXPECT_EQ(result.groups, executeNaive(storage, conditions, options).groups);
    }
}

TEST(SegmentTest, PagesAcrossSegments) {
    const auto segments = buildSegments(generateLogs(10), 3);
    QueryOptions options;
    options.page = 2;
    options.limit = 4;
    int searched = 0;
    const auto result = executeSegmentedIndexed(segments, {}, options, searched);
    EXPECT_EQ(result.total, 10u);
    ASSERT_EQ(result.records.size(), 4u);
    EXPECT_EQ(result.records.front().id, 5);
    EXPECT_EQ(result.records.back().id, 8);
}

}  // namespace
}  // namespace datara
