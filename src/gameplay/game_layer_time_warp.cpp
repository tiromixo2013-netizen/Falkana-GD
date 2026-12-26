#include "falkana/gameplay/game_layer_time_warp.hpp"

namespace falkana::gameplay {
namespace {
constexpr float kMinimumTimeWarp = 0.10000000149011612f;
constexpr float kMaximumTimeWarp = 2.0f;
}

void GameLayerTimeWarpPort::update(
    GameLayerTimeWarpState& state, float requestedTimeWarp,
    ApplyTimeWarp apply, void* context) noexcept {
    if (requestedTimeWarp > kMaximumTimeWarp) {
        state.baseInterval = kMaximumTimeWarp;
        state.queuedTimeWarp = 0.0f;
        return;
    }

    if (kMinimumTimeWarp < requestedTimeWarp) {
        if (requestedTimeWarp <= kMaximumTimeWarp) {
            state.baseInterval = requestedTimeWarp;
            state.queuedTimeWarp = 0.0f;
            if (requestedTimeWarp == 1.0f && apply != nullptr)
                apply(context, 1.0f);
            return;
        }
    }

    state.baseInterval = kMinimumTimeWarp;
    state.queuedTimeWarp = 0.0f;
}

} // namespace falkana::gameplay
