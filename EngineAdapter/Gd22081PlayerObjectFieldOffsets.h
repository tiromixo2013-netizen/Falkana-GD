#pragma once

#include <cstddef>
#include <cstdint>

namespace falkana::gd22081::abi {

// Byte offsets observed in Geometry Dash 2.2081 ARM64 libcocos2dcpp.so.
// These describe the ORIGINAL RobTop PlayerObject memory layout only.
// They are not Axmol Node offsets and must never be applied to shadow nodes.
enum class PlayerObjectField : std::size_t {
    PlayerMode = 0x0384,
    CheckpointMode = 0x05e5,
    LastGroundObject = 0x05f0,
    GroundCollisionTimer = 0x0ab4,
    CeilingCollisionTimer = 0x0ab8,
    JumpVariable95d = 0x095d,
    JumpVariable95e = 0x095e,
    JumpVariable961 = 0x0961,
    JumpVariable962 = 0x0962,
    JumpVariable963 = 0x0963,
    JumpVariable964 = 0x0964,
    JumpVariable965 = 0x0965,
    JumpVariable966 = 0x0966, // passed as the fourth argument to GJBaseGameLayer::gameEventTriggered
    Gravity = 0x07a8,
    ReferenceHeight = 0x07e0,
    YVelocity = 0x0978,
    GravityFlipped = 0x0997,
    IsShip = 0x0991,
    IsBird = 0x0992,
    IsSwing = 0x0994,
    ModeFlag993 = 0x0993,
    ModeFlag995 = 0x0995,
    ModeFlag996 = 0x0996,
    GroundStickBlocked = 0x095e,
    FallingFlag99b = 0x099b,
    FallingFlag99c = 0x099c,
    FallingFlag549 = 0x0549,
    FallingFlagB40 = 0x0b40,
    UpsideDown = 0x0a69,
    CurrentHeight = 0x0a70,
    GameLayer = 0x0c18,
};

constexpr std::size_t offsetOf(PlayerObjectField field) noexcept {
    return static_cast<std::size_t>(field);
}

static_assert(offsetOf(PlayerObjectField::PlayerMode) == 0x0384);
static_assert(offsetOf(PlayerObjectField::CheckpointMode) == 0x05e5);
static_assert(offsetOf(PlayerObjectField::LastGroundObject) == 0x05f0);
static_assert(offsetOf(PlayerObjectField::GroundCollisionTimer) == 0x0ab4);
static_assert(offsetOf(PlayerObjectField::CeilingCollisionTimer) == 0x0ab8);
static_assert(offsetOf(PlayerObjectField::JumpVariable95d) == 0x095d);
static_assert(offsetOf(PlayerObjectField::JumpVariable95e) == 0x095e);
static_assert(offsetOf(PlayerObjectField::JumpVariable961) == 0x0961);
static_assert(offsetOf(PlayerObjectField::JumpVariable962) == 0x0962);
static_assert(offsetOf(PlayerObjectField::JumpVariable963) == 0x0963);
static_assert(offsetOf(PlayerObjectField::JumpVariable964) == 0x0964);
static_assert(offsetOf(PlayerObjectField::JumpVariable965) == 0x0965);
static_assert(offsetOf(PlayerObjectField::JumpVariable966) == 0x0966);
static_assert(offsetOf(PlayerObjectField::Gravity) == 0x07a8);
static_assert(offsetOf(PlayerObjectField::ReferenceHeight) == 0x07e0);
static_assert(offsetOf(PlayerObjectField::YVelocity) == 0x0978);
static_assert(offsetOf(PlayerObjectField::GravityFlipped) == 0x0997);
static_assert(offsetOf(PlayerObjectField::IsShip) == 0x0991);
static_assert(offsetOf(PlayerObjectField::IsBird) == 0x0992);
static_assert(offsetOf(PlayerObjectField::IsSwing) == 0x0994);
static_assert(offsetOf(PlayerObjectField::ModeFlag993) == 0x0993);
static_assert(offsetOf(PlayerObjectField::ModeFlag995) == 0x0995);
static_assert(offsetOf(PlayerObjectField::ModeFlag996) == 0x0996);
static_assert(offsetOf(PlayerObjectField::GroundStickBlocked) == 0x095e);
static_assert(offsetOf(PlayerObjectField::UpsideDown) == 0x0a69);
static_assert(offsetOf(PlayerObjectField::CurrentHeight) == 0x0a70);
static_assert(offsetOf(PlayerObjectField::GameLayer) == 0x0c18);

// Accessors deliberately require an explicit byte span supplied by a validated
// original-object adapter. This prevents accidental reads from an Axmol object.
struct OriginalObjectBytes final {
    const std::byte* data{nullptr};
    std::size_t size{0};

    bool contains(PlayerObjectField field, std::size_t width) const noexcept {
        const auto offset = offsetOf(field);
        return data != nullptr && offset <= size && width <= size - offset;
    }
};

} // namespace falkana::gd22081::abi
