#pragma once

#include "datara/message.h"

#include <array>
#include <cstdint>
#include <type_traits>

namespace datara {

struct CanFrame {
    std::uint32_t id = 0;
    std::uint8_t bus = 0;
    std::uint8_t length = 0;
    std::array<std::uint8_t, 8> data{};

    bool operator==(const CanFrame&) const = default;
};

// the fields only add up to 14 and the compiler pads the end to keep id aligned in arrays
static_assert(sizeof(CanFrame) == 16);
static_assert(std::is_trivially_copyable_v<CanFrame>);

struct CanMessage {
    MessageHeader header;
    CanFrame frame;

    bool operator==(const CanMessage&) const = default;
};

static_assert(sizeof(CanMessage) == 48);
static_assert(std::is_trivially_copyable_v<CanMessage>);

}  // namespace datara
