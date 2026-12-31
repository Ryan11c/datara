#include "datara/can_source.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <limits>
#include <span>
#include <stdexcept>
#include <vector>

namespace datara {
namespace {

CanSourceConfig faultyConfig() {
    CanSourceConfig config;
    config.faults.skipRate = 0.05;
    config.faults.delayRate = 0.05;
    config.faults.reorderRate = 0.05;
    return config;
}

std::vector<CanMessage> generate(const CanSourceConfig& config, std::size_t count) {
    CanSource source(config);
    std::vector<CanMessage> messages(count);
    source.fill(messages);
    return messages;
}

TEST(CanSourceTest, SameSeedGivesSameMessages) {
    EXPECT_EQ(generate(faultyConfig(), 1'000), generate(faultyConfig(), 1'000));
}

TEST(CanSourceTest, DifferentSeedsGiveDifferentMessages) {
    CanSourceConfig other;
    other.seed = 43;
    EXPECT_NE(generate(CanSourceConfig{}, 100), generate(other, 100));
}

TEST(CanSourceTest, SpanSizeDoesNotChangeTheMessages) {
    CanSourceConfig config = faultyConfig();
    // high enough that plenty of swaps land on the edge of a span
    config.faults.reorderRate = 0.5;

    CanSource source(config);
    std::vector<CanMessage> pieces(1'000);
    const std::span<CanMessage> all(pieces);
    for (std::size_t start = 0; start < all.size(); start += 7) {
        source.fill(all.subspan(start, std::min<std::size_t>(7, all.size() - start)));
    }
    EXPECT_EQ(pieces, generate(config, 1'000));
}

TEST(CanSourceTest, HeaderDescribesThePayload) {
    CanSourceConfig config;
    config.topicId = 7;
    config.bus = 2;
    config.startTimeNs = 1'000;
    config.periodNs = 10;

    const auto messages = generate(config, 100);
    for (std::size_t i = 0; i < messages.size(); ++i) {
        const auto& [header, frame] = messages[i];
        EXPECT_EQ(header.sequence, i);
        EXPECT_EQ(header.topicId, 7u);
        EXPECT_EQ(header.payloadSize, sizeof(CanFrame));
        EXPECT_EQ(header.sensorTimeNs, 1'000 + static_cast<std::int64_t>(i) * 10);
        EXPECT_EQ(header.receiveTimeNs, header.sensorTimeNs);
        EXPECT_EQ(frame.bus, 2);
        EXPECT_EQ(frame.length, 8);
        EXPECT_LE(frame.id, 0x7FFu);
    }
}

TEST(CanSourceTest, DelayOnlyMovesReceiveTime) {
    CanSourceConfig config;
    config.faults.delayRate = 0.1;
    CanSource source(config);
    std::vector<CanMessage> messages(1'000);
    source.fill(messages);

    std::uint64_t late = 0;
    for (std::size_t i = 0; i < messages.size(); ++i) {
        const MessageHeader& header = messages[i].header;
        EXPECT_EQ(header.sequence, i);
        EXPECT_EQ(header.sensorTimeNs, static_cast<std::int64_t>(i) * config.periodNs);
        if (header.receiveTimeNs != header.sensorTimeNs) {
            EXPECT_EQ(header.receiveTimeNs - header.sensorTimeNs, config.faults.delayNs);
            ++late;
        }
    }
    EXPECT_GT(late, 0u);
    EXPECT_EQ(late, source.faults().delayed);
}

TEST(CanSourceTest, RejectsInvalidRates) {
    for (const double rate : {-0.1, 1.1, std::numeric_limits<double>::quiet_NaN()}) {
        SCOPED_TRACE(rate);
        CanSourceConfig skip;
        skip.faults.skipRate = rate;
        EXPECT_THROW(CanSource{skip}, std::invalid_argument);
        CanSourceConfig delay;
        delay.faults.delayRate = rate;
        EXPECT_THROW(CanSource{delay}, std::invalid_argument);
        CanSourceConfig reorder;
        reorder.faults.reorderRate = rate;
        EXPECT_THROW(CanSource{reorder}, std::invalid_argument);
    }

    CanSourceConfig skipEverything;
    skipEverything.faults.skipRate = 1.0;
    EXPECT_THROW(CanSource{skipEverything}, std::invalid_argument);
}

}  // namespace
}  // namespace datara
