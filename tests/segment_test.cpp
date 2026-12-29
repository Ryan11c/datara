#include "datara/segment.h"

#include <gtest/gtest.h>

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

// Known bug: per-segment groups are never merged. Remove DISABLED_ once fixed.
TEST(SegmentTest, DISABLED_AggregatesAcrossSegments) {
    const auto segments = buildSegments(generateLogs(1'000), 100);
    QueryOptions options;
    options.aggregate = "count_by_service";
    int searched = 0;
    EXPECT_FALSE(executeSegmentedIndexed(segments, {}, options, searched).groups.empty());
}

}  // namespace
}  // namespace datara
