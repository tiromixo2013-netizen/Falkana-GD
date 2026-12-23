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

struct Gd22FlyingStateInput {
    bool mode991{false};
    bool mode992{false};
    bool mode994{false};
    bool mode99c{false};
    bool mode993{false};
    bool mode996{false};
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

    static bool playerIsFalling(const Gd22FallingInput& s) noexcept {
        if (s.gravityFlipped)
            return s.yVelocity > -static_cast<double>(s.threshold);
        return s.yVelocity < static_cast<double>(s.threshold);
    }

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

    // Exact PlayerObject::playerIsMovingUp() predicate at Ghidra VA 0x62537c.
    static bool playerIsMovingUp(double yVelocity, bool gravityFlipped) noexcept {
        return gravityFlipped ? (yVelocity < 0.0) : (yVelocity > 0.0);
    }

    // Exact PlayerObject::isFlying() OR chain at Ghidra VA 0x007253bc.
    static bool isFlying(const Gd22FlyingStateInput& s) noexcept {
        return s.mode991 || s.mode992 || s.mode994 || s.mode99c;
    }

    // Exact PlayerObject::getActiveMode() return values at VA 0x626380.
    static int activeMode(const Gd22FlyingStateInput& s) noexcept {
        if (isFlying(s)) return 5;
        if (s.mode993) return 16;
        return s.mode996 ? 33 : 6;
    }

    // Exact PlayerObject::isInBasicMode() at VA 0x626c20.
    static bool isInBasicMode(const Gd22FlyingStateInput& s) noexcept {
        return !isFlying(s) && (s.mode993 || !s.mode996);
    }
};

} // namespace falkana::gameplay
