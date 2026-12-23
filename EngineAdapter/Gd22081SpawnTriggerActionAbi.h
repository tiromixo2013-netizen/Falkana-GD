#pragma once

#include "Gd22SpawnTriggerAction.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <span>

namespace falkana::gd22081::abi {

// Verified scalar layout used by SpawnTriggerAction::step/isFinished
// (2.2081 ARM64). This is a bounded byte view, not a C++ class cast.
struct SpawnTriggerActionBytes final {
    static constexpr std::size_t finishedOffset = 0;
    static constexpr std::size_t skipOffset = 1;
    static constexpr std::size_t durationOffset = 8;
    static constexpr std::size_t elapsedOffset = 16;
    static constexpr std::size_t minimumSize = elapsedOffset + sizeof(double);

    static bool read(std::span<const std::byte> bytes,
                     gameplay::Gd22SpawnTriggerActionState& output) noexcept {
        if (bytes.size() < minimumSize)
            return false;
        gameplay::Gd22SpawnTriggerActionState candidate{};
        std::memcpy(&candidate.finishedAt0, bytes.data() + finishedOffset, 1);
        std::memcpy(&candidate.skipAt1, bytes.data() + skipOffset, 1);
        std::memcpy(&candidate.durationAt8, bytes.data() + durationOffset,
                    sizeof(candidate.durationAt8));
        std::memcpy(&candidate.elapsedAt16, bytes.data() + elapsedOffset,
                    sizeof(candidate.elapsedAt16));
        output = candidate;
        return true;
    }

    // Commit only the two scalar fields changed by step(), after the
    // caller has validated every action in the queue.
    static bool writeStepState(std::span<std::byte> bytes,
                               const gameplay::Gd22SpawnTriggerActionState& state) noexcept {
        if (bytes.size() < minimumSize)
            return false;
        std::memcpy(bytes.data() + finishedOffset, &state.finishedAt0, 1);
        std::memcpy(bytes.data() + elapsedOffset, &state.elapsedAt16,
                    sizeof(state.elapsedAt16));
        return true;
    }

    // Stage the exact scalar operation in a local snapshot, then publish only
    // the two fields changed by step(). A truncated byte span is untouched.
    static bool step(std::span<std::byte> bytes, float deltaTime) noexcept {
        if (bytes.size() < minimumSize)
            return false;
        gameplay::Gd22SpawnTriggerActionState state{};
        if (!read(std::span<const std::byte>(bytes.data(), bytes.size()), state))
            return false;
        gameplay::gd22SpawnTriggerStep(state, deltaTime);
        return writeStepState(bytes, state);
    }
};

static_assert(SpawnTriggerActionBytes::minimumSize == 24);

} // namespace falkana::gd22081::abi
