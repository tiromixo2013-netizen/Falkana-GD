#pragma once

namespace falkana::gameplay {

struct GameLayerTimeWarpState {
    float baseInterval{};
    float queuedTimeWarp{};
};

class GameLayerTimeWarpPort {
public:
    using ApplyTimeWarp = void (*)(void* context, float value);

    // Port of GJBaseGameLayer::updateTimeWarp(float), ELF VA 0x00854904.
    static void update(GameLayerTimeWarpState&, float requestedTimeWarp,
                       ApplyTimeWarp apply = nullptr,
                       void* context = nullptr) noexcept;
};

} // namespace falkana::gameplay
