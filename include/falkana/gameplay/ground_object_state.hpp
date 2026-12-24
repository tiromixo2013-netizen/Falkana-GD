#pragma once

#include <cstdint>

namespace falkana::gameplay {

struct GroundObjectState {
    std::uintptr_t lastGroundObject{};
    std::uint32_t groundFlagTimer{};
    std::uint32_t secondaryGroundFlagTimer{};
};

struct GroundObjectView {
    std::uintptr_t handle{};
    bool hasPrimaryGroundFlag{};
    bool hasSecondaryGroundFlag{};
};

// Recovered from PlayerObject::updateLastGroundObject(GameObject*) at 0x007232fc.
void updateLastGroundObject(GroundObjectState& player, const GroundObjectView* object) noexcept;

} // namespace falkana::gameplay
