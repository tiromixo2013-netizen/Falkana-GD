#pragma once

namespace falkana::gameplay {

struct Gd22SafeFlipInput {
    double referenceHeight{0.0}; // original PlayerObject + 0x7e0
    double currentHeight{0.0};   // original PlayerObject + 0xa70
    float threshold{0.0f};
};

struct Gd22FallingInput {
    double yVelocity{0.0};
    bool gravityFlipped{false};
    float threshold{0.0f};
};

// Inputs needed by the exact PlayerObject::playerIsFallingBugged() branch tree.
struct Gd22BuggedFallingInput {
    double gravity{0.0};        // original PlayerObject + 0x7a8
    double yVelocity{0.0};      // original PlayerObject + 0x978
    bool upsideDown{false};     // original PlayerObject + 0xa69
    bool gravityFlipped{false}; // original PlayerObject + 0x997
    bool flag99b{false};
    bool flagB40{false};
    bool flag99c{false};
    bool flag549{false};
};

class Gd22OriginalPredicates final {
public:
    static int flipMod(bool gravityFlipped) noexcept {
        return gravityFlipped ? -1 : 1;
    }

    static bool isSafeFlip(const Gd22SafeFlipInput& s) noexcept {
        if (s.referenceHeight == 0.0)
            return false;
        return (s.currentHeight - s.referenceHeight) <
               static_cast<double>(s.threshold);
    }

    // Exact helper at ELF VA 0x006252d0:
    // normal gravity compares velocity < threshold; flipped compares
    // velocity > -threshold.
    static bool playerIsFalling(const Gd22FallingInput& s) noexcept {
        if (s.gravityFlipped)
            return s.yVelocity > -static_cast<double>(s.threshold);
        return s.yVelocity < static_cast<double>(s.threshold);
    }

    // Exact branch behavior of PlayerObject::playerIsFallingBugged()
    // at ELF VA 0x00625304, including its four-flag fallback.
    static bool playerIsFallingBugged(const Gd22BuggedFallingInput& s) noexcept {
        const bool useFallback = s.flag99b || s.flagB40 || s.flag99c || s.flag549;
        if (useFallback) {
            const float threshold = static_cast<float>(s.gravity + s.gravity);
            return playerIsFalling({s.yVelocity, s.gravityFlipped, threshold});
        }

        float gravityAsFloat = static_cast<float>(s.gravity);
        if (s.upsideDown)
            gravityAsFloat = -gravityAsFloat;

        if (!s.gravityFlipped) {
            const float threshold = gravityAsFloat + gravityAsFloat;
            return s.yVelocity < static_cast<double>(threshold);
        }

        const double threshold = s.gravity + s.gravity;
        return s.yVelocity > threshold;
    }
};

} // namespace falkana::gameplay
