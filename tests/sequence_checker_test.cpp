#include "datara/sequence_checker.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <cstdint>
#include <initializer_list>
#include <span>
#include <vector>

#include "datara/can_source.h"

namespace datara {
namespace {

void observeAll(SequenceChecker& checker, std::uint32_t topicId,
                std::initializer_list<std::uint64_t> sequences) {
    for (const std::uint64_t sequence : sequences) {
        MessageHeader header;
        header.topicId = topicId;
        header.sequence = sequence;
        checker.observe(header);
    }
}

void expectReport(const SequenceReport& report, std::uint64_t received, std::uint64_t missing,
                  std::uint64_t outOfOrder) {
    EXPECT_EQ(report.received, received);
    EXPECT_EQ(report.missing, missing);
    EXPECT_EQ(report.outOfOrder, outOfOrder);
}

TEST(SequenceCheckerTest, CleanStreamHasNoFaults) {
    SequenceChecker checker;
    observeAll(checker, 0, {0, 1, 2, 3});
    expectReport(checker.report(0), 4, 0, 0);
}

TEST(SequenceCheckerTest, CountsEveryMessageInAGap) {
    SequenceChecker checker;
    observeAll(checker, 0, {0, 1, 5});
    expectReport(checker.report(0), 3, 3, 0);
}

TEST(SequenceCheckerTest, NoticesWhenTheFirstMessageIsLost) {
    SequenceChecker checker;
    observeAll(checker, 0, {1, 2});
    expectReport(checker.report(0), 2, 1, 0);
}

TEST(SequenceCheckerTest, LateMessageIsOutOfOrderAndNotMissing) {
    SequenceChecker checker;
    observeAll(checker, 0, {0, 2, 1, 3});
    expectReport(checker.report(0), 4, 0, 1);
}

TEST(SequenceCheckerTest, TopicsAreIndependent) {
    SequenceChecker checker;
    observeAll(checker, 1, {0, 1});
    observeAll(checker, 2, {0, 3});
    observeAll(checker, 1, {2});
    observeAll(checker, 2, {2});
    expectReport(checker.report(1), 3, 0, 0);
    expectReport(checker.report(2), 3, 1, 1);
    expectReport(checker.report(99), 0, 0, 0);
}

TEST(SequenceCheckerTest, FindsExactlyTheInjectedFaults) {
    CanSourceConfig config;
    config.faults.skipRate = 0.05;
    config.faults.delayRate = 0.05;
    config.faults.reorderRate = 0.05;
    CanSource source(config);
    SequenceChecker checker;

    std::vector<CanMessage> messages(10'000);
    source.fill(messages);
    std::uint64_t highest = 0;
    for (const CanMessage& message : messages) {
        checker.observe(message.header);
        highest = std::max(highest, message.header.sequence);
    }

    // stop right after a swap finishes or the held message would look missing
    CanMessage last = messages.back();
    while (last.header.sequence >= highest) {
        highest = last.header.sequence;
        source.fill(std::span(&last, 1));
        checker.observe(last.header);
    }

    const SequenceReport report = checker.report(config.topicId);
    EXPECT_GT(report.missing, 0u);
    EXPECT_GT(report.outOfOrder, 0u);
    EXPECT_EQ(report.missing, source.faults().skipped);
    EXPECT_EQ(report.outOfOrder, source.faults().reordered);
}

}  // namespace
}  // namespace datara
