#include "datara/query.h"

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "datara/index.h"
#include "datara/storage.h"
#include "datara/synthetic.h"

namespace datara {
namespace {

using ::testing::ElementsAre;

std::vector<int> ids(const QueryResult& result) {
    std::vector<int> output;
    for (const auto& record : result.records) {
        output.push_back(record.id);
    }
    return output;
}

class QueryTest : public ::testing::Test {
protected:
    void SetUp() override {
        add({1, 101, "auth", "INFO", 200, 42, ""});
        add({2, 102, "payments", "ERROR", 500, 312, ""});
        add({3, 103, "auth", "ERROR", 401, 180, ""});
        add({4, 104, "auth", "INFO", 200, 128, ""});
        index_.build(storage_);
    }

    void add(LogRecord record) {
        storage_.add(std::move(record));
    }

    QueryResult run(const std::string& query, const QueryOptions& options = {}) const {
        return executeIndexed(storage_, index_, parseQuery(query), options);
    }

    LogStorage storage_;
    LogIndex index_;
};

TEST_F(QueryTest, CombinesConditionsWithAnd) {
    EXPECT_THAT(ids(run("service = auth AND latency > 100")), ElementsAre(3, 4));
}

TEST_F(QueryTest, RangeBoundsAreExclusive) {
    EXPECT_THAT(ids(run("ts > 101 AND ts < 104")), ElementsAre(2, 3));
}

TEST_F(QueryTest, FiltersOnFieldWithoutAnIndex) {
    EXPECT_THAT(ids(run("status = 200")), ElementsAre(1, 4));
}

TEST_F(QueryTest, ReturnsRequestedPage) {
    QueryOptions options;
    options.page = 2;
    options.limit = 3;
    const auto result = run("", options);
    EXPECT_EQ(result.total, 4u);
    EXPECT_THAT(ids(result), ElementsAre(4));
}

TEST_F(QueryTest, AveragesLatencyByService) {
    QueryOptions options;
    options.aggregate = "avg_latency_by_service";
    const auto result = run("latency > 100", options);
    ASSERT_EQ(result.groups.size(), 2u);
    EXPECT_EQ(result.groups[0].first, "auth");
    EXPECT_DOUBLE_EQ(result.groups[0].second, 154.0);
    EXPECT_EQ(result.groups[1].first, "payments");
    EXPECT_DOUBLE_EQ(result.groups[1].second, 312.0);
}

TEST_F(QueryTest, RejectsConditionWithoutOperator) {
    EXPECT_THROW(parseQuery("service auth"), std::runtime_error);
}

// 50k rows because aggregation only uses threads at 10k+ matches
TEST(QueryModesTest, NaiveIndexedAndThreadedAgree) {
    LogStorage storage;
    for (auto& record : generateLogs(50'000)) {
        storage.add(std::move(record));
    }
    LogIndex index;
    index.build(storage);

    const auto conditions = parseQuery("level = INFO AND latency > 200");
    QueryOptions single;
    single.useThreads = false;
    QueryOptions threaded;

    const auto expected = ids(executeNaive(storage, conditions, single));
    ASSERT_FALSE(expected.empty());
    EXPECT_EQ(ids(executeIndexed(storage, index, conditions, single)), expected);
    EXPECT_EQ(ids(executeIndexed(storage, index, conditions, threaded)), expected);

    single.aggregate = threaded.aggregate = "count_by_service";
    EXPECT_EQ(executeIndexed(storage, index, conditions, threaded).groups,
              executeNaive(storage, conditions, single).groups);
}

TEST(QueryNumbers, RejectsInvalidNumbers) {
    LogStorage storage;
    storage.add({1, 1, "auth", "INFO", 200, 500, ""});
    LogIndex index;
    index.build(storage);

    for (const std::string value : {"100abc", "abc", "", "1.5", "99999999999999999999"}) {
        SCOPED_TRACE(value);
        const auto conditions = parseQuery("latency > " + value);
        EXPECT_THROW(executeNaive(storage, conditions), std::runtime_error);
        EXPECT_THROW(executeIndexed(storage, index, conditions), std::runtime_error);
    }
}

TEST(QueryNumbers, AcceptsNegativeAndLargeNumbers) {
    LogStorage storage;
    storage.add({1, 1, "auth", "INFO", 200, 500, ""});
    LogIndex index;
    index.build(storage);

    for (const std::string query : {"latency > -1", "latency < 3000000000"}) {
        SCOPED_TRACE(query);
        const auto conditions = parseQuery(query);
        EXPECT_THAT(ids(executeNaive(storage, conditions)), ElementsAre(1));
        EXPECT_THAT(ids(executeIndexed(storage, index, conditions)), ElementsAre(1));
    }
}

TEST(QueryModesTest, DuplicateIdsKeepBothRecords) {
    LogStorage storage;
    storage.add({1, 10, "auth", "INFO", 200, 5, ""});
    storage.add({1, 20, "auth", "INFO", 200, 6, ""});
    LogIndex index;
    index.build(storage);
    const auto result = executeIndexed(storage, index, parseQuery("service = auth"));
    ASSERT_EQ(result.records.size(), 2u);
    EXPECT_EQ(result.records[0].ts, 10);
    EXPECT_EQ(result.records[1].ts, 20);
}

}  // namespace
}  // namespace datara
