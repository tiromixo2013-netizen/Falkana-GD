#include "Gd22081TimeWarpPhaseAdapter.h"

#include <array>
#include <cassert>
#include <cstddef>
#include <cstring>

using namespace falkana;

static float load(const std::array<std::byte, 0x340>& bytes, std::size_t offset) {
    float value = 0.0f;
    std::memcpy(&value, bytes.data() + offset, sizeof(value));
    return value;
}

int main() {
    std::array<std::byte, 0x340> layerBytes{};
    gameplay::Gd22081TimeWarpPhaseAdapter adapter;
    core::Gd22SimulationPipeline::PhaseCallbacks callbacks{};
    bool consumed = false;

    const bool bound = adapter.bind(
        callbacks,
        [&](const core::Gd22PhaseContext& context,
            gd22081::abi::GJBaseGameLayerMutableBytes& layer,
            float& requested) {
            assert(context.phase == core::Gd22Phase::TimeModifications);
            layer = {layerBytes.data(), layerBytes.size()};
            requested = 1.75f;
            return true;
        },
        [&](const core::Gd22PhaseContext& context,
            const gd22081::abi::Gd22081TimeWarpResult& result) {
            assert(context.phase == core::Gd22Phase::TimeModifications);
            assert(result.appliedTimewarp == 1.75f);
            consumed = true;
            return true;
        });

    assert(bound);
    assert(callbacks[static_cast<std::size_t>(core::Gd22Phase::TimeModifications)]);
    callbacks[static_cast<std::size_t>(core::Gd22Phase::TimeModifications)](
        {core::Gd22Phase::TimeModifications, 1, 0, 1, 1.0 / 240.0, 1.0 / 240.0, 1.0 / 240.0, 0});
    assert(consumed);
    assert(load(layerBytes, 0x330) == 1.75f);
    assert(load(layerBytes, 0x334) == 0.0f);
    return 0;
}
