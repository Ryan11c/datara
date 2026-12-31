#include "datara/can_source.h"

#include <stdexcept>

namespace datara {

namespace {

// written so that nan fails too
bool isRate(double value) {
    return value >= 0.0 && value <= 1.0;
}

}  // namespace

CanSource::CanSource(const CanSourceConfig& config) : config_(config), rng_(config.seed) {
    const FaultConfig& faults = config_.faults;
    if (!isRate(faults.skipRate) || !isRate(faults.delayRate) || !isRate(faults.reorderRate)) {
        throw std::invalid_argument("fault rates must be between 0 and 1");
    }
    // skipping everything would leave fill looping forever
    if (faults.skipRate == 1.0) {
        throw std::invalid_argument("skipRate must be below 1");
    }
}

void CanSource::fill(std::span<CanMessage> out) {
    for (CanMessage& slot : out) {
        if (held_) {
            slot = *held_;
            held_.reset();
            // counted on arrival because that is when the checker can see it
            ++faults_.reordered;
            continue;
        }

        slot = nextMessage();
        if (roll(config_.faults.reorderRate)) {
            held_ = slot;
            slot = nextMessage();
        }
    }
}

FaultCounts CanSource::faults() const {
    return faults_;
}

CanMessage CanSource::nextMessage() {
    while (roll(config_.faults.skipRate)) {
        ++nextSequence_;
        ++faults_.skipped;
    }

    CanMessage message;
    message.header.sequence = nextSequence_++;
    message.header.topicId = config_.topicId;
    message.header.payloadSize = sizeof(CanFrame);
    message.header.sensorTimeNs =
        config_.startTimeNs + static_cast<std::int64_t>(message.header.sequence) * config_.periodNs;
    // not a real clock because the same seed has to give the same messages
    message.header.receiveTimeNs = message.header.sensorTimeNs;
    if (roll(config_.faults.delayRate)) {
        message.header.receiveTimeNs += config_.faults.delayNs;
        ++faults_.delayed;
    }

    // standard can ids are 11 bits
    message.frame.id = static_cast<std::uint32_t>(rng_() & 0x7FF);
    message.frame.bus = config_.bus;
    message.frame.length = 8;
    std::uint64_t bits = rng_();
    for (std::uint8_t& byte : message.frame.data) {
        byte = static_cast<std::uint8_t>(bits & 0xFF);
        bits >>= 8;
    }
    return message;
}

// std distributions can differ between linux and mac so turn the top 53 bits into 0 to 1 by hand
bool CanSource::roll(double rate) {
    return static_cast<double>(rng_() >> 11) * 0x1.0p-53 < rate;
}

}  // namespace datara
