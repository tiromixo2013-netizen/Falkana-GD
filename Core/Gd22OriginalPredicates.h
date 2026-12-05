#pragma once

namespace falkana::gameplay {

// Typed inputs for small, verified Geometry Dash 2.2081 predicates.
// These deliberately expose values, not RobTop object offsets or Cocos types.
struct Gd22SafeFlipInput {
    double referenceHeight{0.0}; // original PlayerObject + 0x7e0
    double currentHeight{0.0};   // original PlayerObject + 0xa70
    float threshold{0.0f};       // original function argument
};

struct Gd22FallingInput {
    double yVelocity{0.0};       // original PlayerObject + 0x978
    bool gravityFlipped{false};  // original PlayerObject + 0x997
    float threshold{0.0f};
};

class Gd22OriginalPredicates final {
public:
    // Exact PlayerObject::flipMod behavior: normal gravity +1, flipped -1.
    static int flipMod(bool gravityFlipped) noexcept {
        return gravityFlipped ? -1 : 1;
    }

private:
public:
    // Exact comparison shape from PlayerObject::isSafeFlip(float), 0x629aa0.
    static bool isSafeFlip(const Gd22SafeFlipInput& s) noexcept {
        if (s.referenceHeight == 0.0)
            return false;
        return (s.currentHeight - s.referenceHeight) <
               static_cast<double>(s.threshold);
    }

    // Exact comparison shape from PlayerObject::playerIsFalling(float), 0x6252d0.
    static bool playerIsFalling(const Gd22FallingInput& s) noexcept {
        const double limit = s.gravityFlipped
            ? -static_cast<double>(s.threshold)
            : static_cast<double>(s.threshold);
        return s.yVelocity > limit;
    }
};

} // namespace falkana::gameplay
