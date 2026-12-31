#pragma once

#include <cstdint>
#include <type_traits>

namespace datara {

struct MessageHeader {
    std::int64_t sensorTimeNs = 0;
    std::int64_t receiveTimeNs = 0;
    std::uint64_t sequence = 0;
    std::uint32_t topicId = 0;
    std::uint32_t payloadSize = 0;

    bool operator==(const MessageHeader&) const = default;
};

// the queues copy these around as raw bytes so the layout should never change by accident
static_assert(sizeof(MessageHeader) == 32);
static_assert(std::is_trivially_copyable_v<MessageHeader>);

}  // namespace datara
