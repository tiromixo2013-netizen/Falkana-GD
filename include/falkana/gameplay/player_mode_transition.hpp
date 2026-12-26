#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>

namespace falkana::gameplay {

// The toggle calls made by PlayerObject::switchedToMode(GameObjectType).
// These are ordered side-effect calls, not independent state bits.
// Exact 2.2081 GameObjectType values for portal targets handled by
// PlayerObject::switchedToMode. Values cross-checked with Geode's 2.2081 enum.
enum class PlayerPortalType : std::uint32_t {
    ShipPortal = 0x05,
    BallPortal = 0x10,
    UfoPortal = 0x13,
    WavePortal = 0x1A,
    RobotPortal = 0x1B,
    SpiderPortal = 0x21,
    SwingPortal = 0x29
};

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
    [[nodiscard]] static PlayerModeTransitionPlan planForTargetType(
        PlayerPortalType type) noexcept {
        return planForTargetType(static_cast<std::uint32_t>(type));
    }

    // Dispatches the original ordered shutdown calls (false, false).
    static void dispatchShutdown(
        const PlayerModeTransitionPlan& plan,
        const Dispatch& dispatch);
};

} // namespace falkana::gameplay
