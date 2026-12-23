#pragma once

#include "Gd22081PlayerObjectFieldOffsets.h"

#include <cstdint>
#include <cstring>
#include <type_traits>

namespace falkana::gd22081::abi {

// Typed snapshot of only the original PlayerObject fields whose offsets and
// scalar widths were confirmed in the 2.2081 ARM64 decompilation.
// This is an ABI boundary helper, not a replacement PlayerObject.
struct PlayerObjectFlyingSnapshot final {
    bool ship{false};
    bool bird{false};
    bool swing{false};
    bool flag99c{false};
    bool groundStickBlocked{false};

    // Exact PlayerObject::isFlying() predicate from the 2.2081 ARM64 body:
    // ship || bird || swing || byte[0x99c].
    bool isFlying() const noexcept { return ship || bird || swing || flag99c; }

    // Exact PlayerObject::canStickToGround(): ship/swing modes consult byte
    // 0x95e; every other mode returns true.
    bool canStickToGround() const noexcept {
        return (ship || swing) ? !groundStickBlocked : true;
    }
};

struct PlayerObjectPhysicsSnapshot final {
    double gravity{0.0};
    double referenceHeight{0.0};
    double yVelocity{0.0};
    double currentHeight{0.0};

    bool gravityFlipped{false};
    bool upsideDown{false};
    bool fallingFlag99b{false};
    bool fallingFlagB40{false};
    bool fallingFlag99c{false};
    bool fallingFlag549{false};

    // Exact PlayerObject::playerIsMovingUp() predicate (Ghidra VA 0x62537c):
    // gravity-flipped players move up while yVelocity < 0; otherwise > 0.
    bool playerIsMovingUp() const noexcept {
        return gravityFlipped ? (yVelocity < 0.0) : (yVelocity > 0.0);
    }
};

class PlayerObjectSnapshotReader final {
public:
    // Returns false without modifying output if the supplied original-object
    // byte range is null, truncated, or any field read would exceed it.
    // The caller must establish object identity/lifetime before constructing
    // OriginalObjectBytes; this reader cannot validate an arbitrary pointer.
    static bool readFlying(const OriginalObjectBytes& bytes,
                           PlayerObjectFlyingSnapshot& output) noexcept {
        PlayerObjectFlyingSnapshot candidate{};
        if (!readFlag(bytes, PlayerObjectField::IsShip, candidate.ship) ||
            !readFlag(bytes, PlayerObjectField::IsBird, candidate.bird) ||
            !readFlag(bytes, PlayerObjectField::IsSwing, candidate.swing) ||
            !readFlag(bytes, PlayerObjectField::FallingFlag99c, candidate.flag99c) ||
            !readFlag(bytes, PlayerObjectField::GroundStickBlocked, candidate.groundStickBlocked)) {
            return false;
        }
        output = candidate;
        return true;
    }

    static bool readPhysics(const OriginalObjectBytes& bytes,
                            PlayerObjectPhysicsSnapshot& output) noexcept {
        PlayerObjectPhysicsSnapshot candidate{};

        if (!readScalar(bytes, PlayerObjectField::Gravity, candidate.gravity) ||
            !readScalar(bytes, PlayerObjectField::ReferenceHeight, candidate.referenceHeight) ||
            !readScalar(bytes, PlayerObjectField::YVelocity, candidate.yVelocity) ||
            !readScalar(bytes, PlayerObjectField::CurrentHeight, candidate.currentHeight) ||
            !readFlag(bytes, PlayerObjectField::GravityFlipped, candidate.gravityFlipped) ||
            !readFlag(bytes, PlayerObjectField::UpsideDown, candidate.upsideDown) ||
            !readFlag(bytes, PlayerObjectField::FallingFlag99b, candidate.fallingFlag99b) ||
            !readFlag(bytes, PlayerObjectField::FallingFlagB40, candidate.fallingFlagB40) ||
            !readFlag(bytes, PlayerObjectField::FallingFlag99c, candidate.fallingFlag99c) ||
            !readFlag(bytes, PlayerObjectField::FallingFlag549, candidate.fallingFlag549)) {
            return false;
        }

        output = candidate;
        return true;
    }

private:
    template <typename T>
    static bool readScalar(const OriginalObjectBytes& bytes,
                           PlayerObjectField field, T& value) noexcept {
        static_assert(std::is_trivially_copyable<T>::value,
                      "ABI scalar reads must be trivially copyable");
        if (!bytes.contains(field, sizeof(T))) {
            return false;
        }
        std::memcpy(&value, bytes.data + offsetOf(field), sizeof(T));
        return true;
    }

    static bool readFlag(const OriginalObjectBytes& bytes,
                         PlayerObjectField field, bool& value) noexcept {
        std::uint8_t raw = 0;
        if (!readScalar(bytes, field, raw)) {
            return false;
        }
        value = raw != 0;
        return true;
    }
};

} // namespace falkana::gd22081::abi
