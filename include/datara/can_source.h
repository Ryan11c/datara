#pragma once

#include "datara/can_frame.h"

#include <cstdint>
#include <optional>
#include <random>
#include <span>

namespace datara {

// each rate is a probability from 0 to 1 but skipRate has to stay below 1
struct FaultConfig {
    double skipRate = 0.0;
    double delayRate = 0.0;
    double reorderRate = 0.0;
    std::int64_t delayNs = 5'000'000;
};

// what was really injected so tests have something exact to compare against
struct FaultCounts {
    std::uint64_t skipped = 0;
    std::uint64_t delayed = 0;
    std::uint64_t reordered = 0;
};

struct CanSourceConfig {
    std::uint64_t seed = 42;
    std::uint32_t topicId = 0;
    std::uint8_t bus = 0;
    std::int64_t startTimeNs = 0;
    std::int64_t periodNs = 1'000'000;
    FaultConfig faults;
};

// one source is one bus and one topic
class CanSource {
public:
    explicit CanSource(const CanSourceConfig& config);

    // always fills the whole span and carries on where the last call stopped
    void fill(std::span<CanMessage> out);

    FaultCounts faults() const;

private:
    CanMessage nextMessage();
    bool roll(double rate);

    CanSourceConfig config_;
    std::mt19937_64 rng_;
    std::uint64_t nextSequence_ = 0;
    FaultCounts faults_;
    // a swap can start at the end of one fill and finish in the next
    std::optional<CanMessage> held_;
};

}  // namespace datara
