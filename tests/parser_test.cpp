#include "datara/parser.h"

#include <gtest/gtest.h>

#include <stdexcept>
#include <string>

namespace datara {
namespace {

TEST(ParserTest, ReadsEveryRecordAndField) {
    const auto records = parseLogsFile(std::string(DATARA_DATA_DIR) + "/logs.json");

    ASSERT_EQ(records.size(), 8u);
    EXPECT_EQ(records[1].id, 2);
    EXPECT_EQ(records[1].ts, 1713900002);
    EXPECT_EQ(records[1].service, "payments");
    EXPECT_EQ(records[1].level, "ERROR");
    EXPECT_EQ(records[1].status, 500);
    EXPECT_EQ(records[1].latency, 312);
    EXPECT_EQ(records[1].message, "charge failed");
}

TEST(ParserTest, ThrowsWhenFileIsMissing) {
    EXPECT_THROW(parseLogsFile("does-not-exist.json"), std::runtime_error);
}

}  // namespace
}  // namespace datara
