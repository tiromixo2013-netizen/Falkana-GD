#include "Gd22081PlayerObjectSnapshotReader.h"

#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstring>

int main() {
    using namespace falkana::gd22081::abi;

    std::array<std::byte, 0x0c20> storage{};
    const auto putDouble = [&storage](PlayerObjectField field, double value) {
        std::memcpy(storage.data() + offsetOf(field), &value, sizeof(value));
    };
    const auto putFlag = [&storage](PlayerObjectField field, std::uint8_t value) {
        std::memcpy(storage.data() + offsetOf(field), &value, sizeof(value));
    };

    putDouble(PlayerObjectField::Gravity, 0.8);
    putDouble(PlayerObjectField::ReferenceHeight, 128.0);
    putDouble(PlayerObjectField::YVelocity, -3.25);
    putDouble(PlayerObjectField::CurrentHeight, 127.5);
    putFlag(PlayerObjectField::GravityFlipped, 1);
    putFlag(PlayerObjectField::UpsideDown, 1);
    putFlag(PlayerObjectField::FallingFlag99b, 0);
    putFlag(PlayerObjectField::FallingFlagB40, 1);
    putFlag(PlayerObjectField::FallingFlag99c, 0);
    putFlag(PlayerObjectField::FallingFlag549, 1);
    putFlag(PlayerObjectField::IsShip, 0);
    putFlag(PlayerObjectField::IsBird, 1);
    putFlag(PlayerObjectField::IsSwing, 0);
    putFlag(PlayerObjectField::GroundStickBlocked, 1);

    PlayerObjectPhysicsSnapshot snapshot{};
    assert(PlayerObjectSnapshotReader::readPhysics(
        OriginalObjectBytes{storage.data(), storage.size()}, snapshot));

    assert(snapshot.gravity == 0.8);
    assert(snapshot.referenceHeight == 128.0);
    assert(snapshot.yVelocity == -3.25);
    assert(snapshot.currentHeight == 127.5);
    assert(snapshot.gravityFlipped);
    assert(snapshot.upsideDown);
    assert(!snapshot.fallingFlag99b);
    assert(snapshot.fallingFlagB40);
    assert(!snapshot.fallingFlag99c);
    assert(snapshot.fallingFlag549);
    assert(snapshot.playerIsMovingUp());
    snapshot.gravityFlipped = false;
    assert(!snapshot.playerIsMovingUp());
    snapshot.yVelocity = 3.25;
    assert(snapshot.playerIsMovingUp());
    snapshot.yVelocity = 0.0;
    assert(!snapshot.playerIsMovingUp());
    snapshot.yVelocity = -3.25;
    snapshot.gravityFlipped = true;

    PlayerObjectFlyingSnapshot flying{};
    assert(PlayerObjectSnapshotReader::readFlying(
        OriginalObjectBytes{storage.data(), storage.size()}, flying));
    assert(!flying.ship);
    assert(flying.bird);
    assert(!flying.swing);
    assert(!flying.flag99c);
    assert(flying.isFlying());
    assert(flying.canStickToGround()); // Non-ship/non-swing modes ignore 0x95e.
    assert(flying.activeMode() == 5);
    assert(!flying.isInBasicMode());

    putFlag(PlayerObjectField::IsBird, 0);
    assert(PlayerObjectSnapshotReader::readFlying(
        OriginalObjectBytes{storage.data(), storage.size()}, flying));
    assert(flying.activeMode() == 6);
    assert(flying.isInBasicMode());
    assert(flying.isInNormalMode());

    // The native isInNormalMode predicate independently excludes raw flag 0x995.
    putFlag(PlayerObjectField::ModeFlag995, 1);
    assert(PlayerObjectSnapshotReader::readFlying(
        OriginalObjectBytes{storage.data(), storage.size()}, flying));
    assert(flying.modeFlag995);
    assert(!flying.isInNormalMode());
    putFlag(PlayerObjectField::ModeFlag995, 0);
    assert(PlayerObjectSnapshotReader::readFlying(
        OriginalObjectBytes{storage.data(), storage.size()}, flying));
    assert(flying.isInNormalMode());
    putFlag(PlayerObjectField::ModeFlag993, 1);
    assert(PlayerObjectSnapshotReader::readFlying(
        OriginalObjectBytes{storage.data(), storage.size()}, flying));
    assert(flying.activeMode() == 16);
    assert(flying.isInBasicMode());
    assert(!flying.isInNormalMode());
    putFlag(PlayerObjectField::ModeFlag993, 0);
    putFlag(PlayerObjectField::ModeFlag996, 1);
    assert(PlayerObjectSnapshotReader::readFlying(
        OriginalObjectBytes{storage.data(), storage.size()}, flying));
    assert(flying.activeMode() == 33);
    assert(!flying.isInBasicMode());
    assert(!flying.isInNormalMode());
    putFlag(PlayerObjectField::ModeFlag996, 0);
    putFlag(PlayerObjectField::IsBird, 1);
    assert(PlayerObjectSnapshotReader::readFlying(
        OriginalObjectBytes{storage.data(), storage.size()}, flying));

    putFlag(PlayerObjectField::IsShip, 1);
    assert(PlayerObjectSnapshotReader::readFlying(
        OriginalObjectBytes{storage.data(), storage.size()}, flying));
    assert(!flying.canStickToGround());
    putFlag(PlayerObjectField::IsShip, 0);
    putFlag(PlayerObjectField::IsSwing, 1);
    assert(PlayerObjectSnapshotReader::readFlying(
        OriginalObjectBytes{storage.data(), storage.size()}, flying));
    assert(!flying.canStickToGround());
    putFlag(PlayerObjectField::GroundStickBlocked, 0);
    assert(PlayerObjectSnapshotReader::readFlying(
        OriginalObjectBytes{storage.data(), storage.size()}, flying));
    assert(flying.canStickToGround());
    putFlag(PlayerObjectField::IsSwing, 0);

    // Each original mode flag is independently represented; all false means
    // the exact binary predicate is false.
    putFlag(PlayerObjectField::IsBird, 0);
    assert(PlayerObjectSnapshotReader::readFlying(
        OriginalObjectBytes{storage.data(), storage.size()}, flying));
    assert(!flying.isFlying());

    // Truncated reads preserve the caller's existing snapshot.
    flying.swing = true;
    assert(!PlayerObjectSnapshotReader::readFlying(
        OriginalObjectBytes{storage.data(), offsetOf(PlayerObjectField::IsSwing)}, flying));
    assert(flying.swing);

    // A truncated original object must fail closed and preserve caller output.
    PlayerObjectPhysicsSnapshot unchanged{};
    unchanged.gravity = 123.0;
    assert(!PlayerObjectSnapshotReader::readPhysics(
        OriginalObjectBytes{storage.data(), offsetOf(PlayerObjectField::CurrentHeight)},
        unchanged));
    assert(unchanged.gravity == 123.0);

    // Null and zero-length ranges are rejected.
    assert(!PlayerObjectSnapshotReader::readPhysics(
        OriginalObjectBytes{nullptr, storage.size()}, unchanged));
    assert(!PlayerObjectSnapshotReader::readPhysics(
        OriginalObjectBytes{storage.data(), 0}, unchanged));

    return 0;
}
