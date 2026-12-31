#pragma once

#include "datara/message.h"

#include <cstdint>
#include <unordered_map>

namespace datara {

struct SequenceReport {
    std::uint64_t received = 0;
    std::uint64_t missing = 0;
    std::uint64_t outOfOrder = 0;
};

// assumes no duplicates because telling one from a late message means remembering every gap
class SequenceChecker {
public:
    void observe(const MessageHeader& header);

    // a topic that was never seen gives an all zero report
    SequenceReport report(std::uint32_t topicId) const;

private:
    struct TopicState {
        // starts at 0 so losing the very first message still counts as a gap
        std::uint64_t expected = 0;
        SequenceReport report;
    };

    std::unordered_map<std::uint32_t, TopicState> topics_;
};

}  // namespace datara
