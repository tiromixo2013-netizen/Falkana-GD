#pragma once

namespace falkana::gameplay::gd22081 {

// Boolean snapshot of fields read by the original 2.2081 PlayerObject mode helpers.
// Names ending in "Flag" intentionally preserve unknown native field semantics.
struct PlayerModeFlags final {
    bool isShip{false};          // PlayerObject + 0x991
    bool isBird{false};          // PlayerObject + 0x992
    bool isSwing{false};         // PlayerObject + 0x994
    bool fallingFlag99c{false};  // PlayerObject + 0x99c
    bool modeFlag993{false};     // PlayerObject + 0x993
    bool modeFlag995{false};     // PlayerObject + 0x995
    bool modeFlag996{false};     // PlayerObject + 0x996
    bool gravityFlipped{false};  // PlayerObject + 0x997
};

// Recovered from PlayerObject::isFlying at VA 0x007253bc.
[[nodiscard]] constexpr bool isFlying(const PlayerModeFlags& flags) noexcept {
    return flags.isShip || flags.isBird || flags.isSwing || flags.fallingFlag99c;
}

// Recovered from PlayerObject::isInNormalMode at VA 0x00726638.
[[nodiscard]] constexpr bool isInNormalMode(const PlayerModeFlags& flags) noexcept {
    return !isFlying(flags) && !flags.modeFlag993 &&
           !flags.modeFlag995 && !flags.modeFlag996;
}

// Recovered from PlayerObject::flipMod at VA 0x00723f90.
[[nodiscard]] constexpr int flipMod(const PlayerModeFlags& flags) noexcept {
    return flags.gravityFlipped ? -1 : 1;
}

} // namespace falkana::gameplay::gd22081
