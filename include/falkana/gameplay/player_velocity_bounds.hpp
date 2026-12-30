#pragma once

namespace falkana::gameplay {

// PlayerObject::update(float) clamps the stored vertical velocity before its
// movement/update gates. The horizontal field is clamped only when +0xB40 is set.
struct PlayerVelocityBoundsInput {
    double verticalVelocity978{};
    double storedHorizontalVelocityAC8{};
    bool flagB40{};
};

struct PlayerVelocityBoundsResult {
    double verticalVelocity978{};
    double storedHorizontalVelocityAC8{};
    bool horizontalVelocityClamped{};
};

class PlayerVelocityBounds {
public:
    // Mirrors the original nested comparisons against double +1000.0/-1000.0.
    // The branch structure is intentional: unordered NaN comparisons follow
    // the original upper-bound assignment path rather than std::clamp semantics.
    static PlayerVelocityBoundsResult apply(
        const PlayerVelocityBoundsInput&) noexcept;
};

} // namespace falkana::gameplay
