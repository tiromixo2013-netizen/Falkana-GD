#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>

namespace falkana::gameplay {

// The toggle calls made by PlayerObject::switchedToMode(GameObjectType).
// These are ordered side-effect calls, not independent state bits.
enum class PlayerModeToggle : std::uint8_t {
    Fly,
    Bird,
    Roll,
    Dart,
    Robot,
    Spider,
    Swing
};

struct PlayerModeDisableCall {
    PlayerModeToggle mode{};
    bool enabled{false};
    bool noEffects{false};
};

struct PlayerModeTransitionPlan {
    std::array<PlayerModeDisableCall, 7> calls{};
    std::size_t count{};

    [[nodiscard]] const PlayerModeDisableCall* begin() const noexcept {
        return calls.data();
    }
    [[nodiscard]] const PlayerModeDisableCall* end() const noexcept {
        return calls.data() + count;
    }
};

// Source: PlayerObject::switchedToMode(GameObjectType), Android64 GD 2.2081,
// Ghidra VA 0x00730A6C. Raw GameObjectType values are intentionally retained
// until the complete enum mapping is cross-checked.
class PlayerModeTransition {
public:
    using Dispatch = std::function<void(PlayerModeToggle, bool enabled, bool noEffects)>;

    [[nodiscard]] static PlayerModeTransitionPlan planForTargetType(
        std::uint32_t rawGameObjectType) noexcept;

    // Dispatches the original ordered shutdown calls (false, false).
    static void dispatchShutdown(
        const PlayerModeTransitionPlan& plan,
        const Dispatch& dispatch);
};

} // namespace falkana::gameplay
