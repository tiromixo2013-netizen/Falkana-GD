#pragma once

#include "falkana/gameplay/physics.hpp"

#include <cstdint>

namespace falkana::gameplay {

// Inputs decoded from GameObject::slopeYPos(float) in the 2.2081 ARM64 binary.
// Keep the two raw flags explicit until the full GameObject member map is complete.
struct GameObjectSlopeGeometry {
    Aabb objectRect{};
    Vec2 boxOffset{}; // getBoxOffset() return: x in .x, y in .y
    bool orientationFlag{}; // raw GameObject byte +0x428
    bool applyFloorTopCorrection{}; // raw GameObject byte +0x430
    bool floorTop{};
};

class GameObjectSlopePort {
public:
    // Exact unsigned enum predicates from GameObject::slopeWallLeft/slopeFloorTop.
    static bool slopeWallLeft(std::uint32_t slopeType) noexcept;
    static bool slopeFloorTop(std::uint32_t slopeType) noexcept;

    // Port of GameObject::slopeYPos(float), ELF VA 0x006479F4.
    // Preserves the original float division before promotion to double and the
    // fused multiply-add operations observed in the ARM64 instruction stream.
    static double slopeYPos(const GameObjectSlopeGeometry&, float x) noexcept;

    // Port of GameObject::slopeYPos(CCRect), selecting the original edge X.
    static double slopeYPosForRect(const GameObjectSlopeGeometry&,
                                   const Aabb& queryRect) noexcept;
};

} // namespace falkana::gameplay
