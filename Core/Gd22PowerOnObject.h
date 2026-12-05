#pragma once

#include <cstdint>
#include <utility>

namespace falkana::gameplay {

// Typed adapter for the exact 2.2081 powerOnObject disassembly.
// Field labels intentionally retain original byte offsets: semantics beyond
// the observed loads/stores are not guessed.
struct Gd22PowerOnObjectState {
    std::int32_t argumentAt534 = 0;       // original object +0x534
    std::uint8_t poweredAt533 = 0;        // original object +0x533
    std::uint8_t poweredAt2F8 = 0;       // original object +0x2f8
    std::uint8_t ringGuardAt404 = 0;     // RingObject +0x404
};

struct Gd22RingPowerOnConditions {
    std::uint8_t managerFlagAt335 = 0;   // GameManager::sharedState() +0x335
    std::uint8_t managerFlagAt25A = 0;   // GameManager::sharedState() +0x25a
};

enum class Gd22RingPowerOnResult : std::uint8_t {
    AlreadyPoweredBeforeCall,
    SuppressedByManagerOrRingFlag,
    SpawnCircleRequested
};

inline void gd22EnhancedPowerOnObject(Gd22PowerOnObjectState& state,
                                      std::int32_t argument) noexcept {
    state.argumentAt534 = argument;
    state.poweredAt533 = 1;
    state.poweredAt2F8 = 1;
}

// The original RingObject override snapshots +0x2f8 BEFORE calling the
// EnhancedGameObject implementation. It then tests the two manager flags and
// RingObject +0x404 before tail-branching to spawnCircle().
template <class SpawnCircle>
Gd22RingPowerOnResult gd22RingPowerOnObject(
    Gd22PowerOnObjectState& state,
    const Gd22RingPowerOnConditions& conditions,
    std::int32_t argument,
    SpawnCircle&& spawnCircle) {
    const bool wasPowered = state.poweredAt2F8 != 0;
    gd22EnhancedPowerOnObject(state, argument);

    if (wasPowered) {
        return Gd22RingPowerOnResult::AlreadyPoweredBeforeCall;
    }
    if (conditions.managerFlagAt335 != 0 ||
        conditions.managerFlagAt25A != 0 ||
        state.ringGuardAt404 != 0) {
        return Gd22RingPowerOnResult::SuppressedByManagerOrRingFlag;
    }

    std::forward<SpawnCircle>(spawnCircle)();
    return Gd22RingPowerOnResult::SpawnCircleRequested;
}

struct Gd22RingSpawnCircleInputs {
    bool playLayerAvailable = false;      // GameManager shared-state +0x1d8 != null
    std::uint8_t ringGuardAt404 = 0;       // RingObject +0x404
    std::int32_t ringObjectIdAt3F4 = 0;    // RingObject +0x3f4
};

struct Gd22RingCircleWaveCreateArgs {
    float argument0 = 5.0F;    // s0 at CCCircleWave::create
    float argument1 = 55.0F;   // s1 loaded from literal pool 0x755e58
    float argument2 = 0.25F;   // s2 at CCCircleWave::create
    bool argument3 = false;    // w0 at CCCircleWave::create
};

enum class Gd22RingSpawnCircleResult : std::uint8_t {
    NoPlayLayer,
    RingGuardSet,
    ExcludedObjectId,
    SpawnRequested
};

// Exact entry guards and create() arguments from RingObject::spawnCircle()
// (ELF 0x755d68, 240 bytes). The callback owns engine-specific wave creation,
// positioning, followObject, layer attachment, and PlayLayer::addCircle.
template <class CreateAndAttach>
Gd22RingSpawnCircleResult gd22RingSpawnCircle(
    const Gd22RingSpawnCircleInputs& inputs,
    CreateAndAttach&& createAndAttach) {
    if (!inputs.playLayerAvailable) {
        return Gd22RingSpawnCircleResult::NoPlayLayer;
    }
    if (inputs.ringGuardAt404 != 0) {
        return Gd22RingSpawnCircleResult::RingGuardSet;
    }
    if (inputs.ringObjectIdAt3F4 == 0xE3B) {
        return Gd22RingSpawnCircleResult::ExcludedObjectId;
    }

    std::forward<CreateAndAttach>(createAndAttach)(
        Gd22RingCircleWaveCreateArgs{});
    return Gd22RingSpawnCircleResult::SpawnRequested;
}

} // namespace falkana::gameplay
