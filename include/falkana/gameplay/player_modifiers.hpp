#pragma once

#include <cstdint>

namespace falkana::gameplay {

// Exact boolean-to-sign helpers recovered from PlayerObject::flipMod
// (0x00723f90) and PlayerObject::reverseMod (0x0072447c).
class PlayerModeModifiers {
public:
    static constexpr int flipMod(bool flipped) noexcept {
        return flipped ? -1 : 1;
    }

    static constexpr int reverseMod(bool reversed) noexcept {
        return reversed ? -1 : 1;
    }
};

// snapRotation360 uses three binary constants. They are explicit inputs so
// the constants can be filled from the original binary without approximation.
struct RotationSnapConstants {
    float lowerThreshold{};
    float upperThreshold{};
    float wrapDelta{};
};

void snapRotation360(float& rotation, const RotationSnapConstants& constants);

} // namespace falkana::gameplay
