#include "Gd22PowerOnObject.h"

#include <cassert>
#include <cstdint>

int main() {
    using namespace falkana::gameplay;

    {
        Gd22PowerOnObjectState state{};
        int spawnCalls = 0;
        const auto result = gd22RingPowerOnObject(
            state, {}, 17, [&] { ++spawnCalls; });
        assert(result == Gd22RingPowerOnResult::SpawnCircleRequested);
        assert(state.argumentAt534 == 17);
        assert(state.poweredAt533 == 1);
        assert(state.poweredAt2F8 == 1);
        assert(spawnCalls == 1);
    }

    {
        // The ring snapshots the old +0x2f8 value, but still invokes the
        // EnhancedGameObject implementation before returning.
        Gd22PowerOnObjectState state{};
        state.poweredAt2F8 = 1;
        int spawnCalls = 0;
        const auto result = gd22RingPowerOnObject(
            state, {}, -4, [&] { ++spawnCalls; });
        assert(result == Gd22RingPowerOnResult::AlreadyPoweredBeforeCall);
        assert(state.argumentAt534 == -4);
        assert(state.poweredAt533 == 1);
        assert(state.poweredAt2F8 == 1);
        assert(spawnCalls == 0);
    }

    for (int blocked = 0; blocked != 3; ++blocked) {
        Gd22PowerOnObjectState state{};
        Gd22RingPowerOnConditions conditions{};
        if (blocked == 0) conditions.managerFlagAt335 = 1;
        if (blocked == 1) conditions.managerFlagAt25A = 1;
        if (blocked == 2) state.ringGuardAt404 = 1;
        int spawnCalls = 0;
        const auto result = gd22RingPowerOnObject(
            state, conditions, 99, [&] { ++spawnCalls; });
        assert(result == Gd22RingPowerOnResult::SuppressedByManagerOrRingFlag);
        assert(state.argumentAt534 == 99);
        assert(state.poweredAt533 == 1);
        assert(state.poweredAt2F8 == 1);
        assert(spawnCalls == 0);
    }

    {
        Gd22PowerOnObjectState state{};
        gd22EnhancedPowerOnObject(state, 123456);
        assert(state.argumentAt534 == 123456);
        assert(state.poweredAt533 == 1);
        assert(state.poweredAt2F8 == 1);
    }
    {
        Gd22RingSpawnCircleInputs inputs{};
        inputs.playLayerAvailable = true;
        inputs.ringObjectIdAt3F4 = 100;
        int createCalls = 0;
        Gd22RingCircleWaveCreateArgs captured{};
        const auto result = gd22RingSpawnCircle(inputs, [&](const auto& args) {
            ++createCalls;
            captured = args;
        });
        assert(result == Gd22RingSpawnCircleResult::SpawnRequested);
        assert(createCalls == 1);
        assert(captured.argument0 == 5.0F);
        assert(captured.argument1 == 55.0F);
        assert(captured.argument2 == 0.25F);
        assert(captured.argument3 == false);
    }

    {
        Gd22RingSpawnCircleInputs inputs{};
        int createCalls = 0;
        assert(gd22RingSpawnCircle(inputs, [&](const auto&) { ++createCalls; }) ==
               Gd22RingSpawnCircleResult::NoPlayLayer);
        inputs.playLayerAvailable = true;
        inputs.ringGuardAt404 = 1;
        assert(gd22RingSpawnCircle(inputs, [&](const auto&) { ++createCalls; }) ==
               Gd22RingSpawnCircleResult::RingGuardSet);
        inputs.ringGuardAt404 = 0;
        inputs.ringObjectIdAt3F4 = 0xE3B;
        assert(gd22RingSpawnCircle(inputs, [&](const auto&) { ++createCalls; }) ==
               Gd22RingSpawnCircleResult::ExcludedObjectId);
        assert(createCalls == 0);
    }

    return 0;
}
