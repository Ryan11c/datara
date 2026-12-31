#include "datara/sequence_checker.h"

namespace datara {

void SequenceChecker::observe(const MessageHeader& header) {
    TopicState& topic = topics_[header.topicId];
    ++topic.report.received;

    if (header.sequence >= topic.expected) {
        topic.report.missing += header.sequence - topic.expected;
        topic.expected = header.sequence + 1;
        return;
    }

    ++topic.report.outOfOrder;
    // it was counted as missing when the gap showed up so take that back
    if (topic.report.missing > 0) {
        --topic.report.missing;
    }
}

SequenceReport SequenceChecker::report(std::uint32_t topicId) const {
    const auto it = topics_.find(topicId);
    return it == topics_.end() ? SequenceReport{} : it->second.report;
}

}  // namespace datara
