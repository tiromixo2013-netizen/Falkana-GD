#include "Gd22081GameObjectCollisionSnapshotReader.h"

#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstring>

using namespace falkana::gd22081::abi;

int main() {
    std::array<std::byte, 0x400> storage{};
    const std::int32_t type = 0x19;
    const float radius = 0.0F;
    const std::uint8_t noTouch = 0;
    const std::uint8_t noCollision = 1;
    const std::uint8_t hasObb = 1;
    std::memcpy(storage.data() + 0x388, &type, sizeof(type));
    std::memcpy(storage.data() + 0x374, &radius, sizeof(radius));
    std::memcpy(storage.data() + 0x28a, &noTouch, sizeof(noTouch));
    std::memcpy(storage.data() + 0x3ba, &noCollision, sizeof(noCollision));
    std::memcpy(storage.data() + 0x2e8, &hasObb, sizeof(hasObb));

    GameObjectCollisionSnapshot snapshot{};
    assert(GameObjectCollisionSnapshotReader::read(
        {storage.data(), storage.size()}, snapshot));
    assert(snapshot.objectType == 0x19);
    assert(snapshot.objectRadius == 0.0F);
    assert(!snapshot.noTouchFlag);
    assert(snapshot.noCollisionFlag);
    assert(snapshot.hasOrientedBox);

    // A truncated original object must fail without partially changing output.
    const auto preserved = snapshot;
    assert(!GameObjectCollisionSnapshotReader::read(
        {storage.data(), 0x3ba}, snapshot));
    assert(snapshot.objectType == preserved.objectType);
    assert(snapshot.objectRadius == preserved.objectRadius);
    assert(snapshot.noTouchFlag == preserved.noTouchFlag);
    assert(snapshot.noCollisionFlag == preserved.noCollisionFlag);
    assert(snapshot.hasOrientedBox == preserved.hasOrientedBox);
    assert(!GameObjectCollisionSnapshotReader::read({nullptr, 0}, snapshot));
    return 0;
}
