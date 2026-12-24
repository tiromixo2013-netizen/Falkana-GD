#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <type_traits>

namespace falkana::gd22081::abi {

// Bounded read-only view of an ORIGINAL 2.2081 Android ARM64 GameObject.
// The offsets below are not valid for Axmol shadow nodes.
struct OriginalGameObjectBytes final {
    const std::byte* data{nullptr};
    std::size_t size{0};

    bool contains(std::size_t offset, std::size_t width) const noexcept {
        return data != nullptr && offset <= size && width <= size - offset;
    }
};

enum class GameObjectCollisionField : std::size_t {
    NoTouchFlag = 0x28a,
    ObjectRadius = 0x374,
    ObjectType = 0x388,
    HasOrientedBox = 0x2e8,
    NoCollisionFlag = 0x3ba
};

constexpr std::size_t offsetOf(GameObjectCollisionField field) noexcept {
    return static_cast<std::size_t>(field);
}

struct GameObjectCollisionSnapshot final {
    std::int32_t objectType{0};
    float objectRadius{0.0F};
    bool noTouchFlag{false};
    bool noCollisionFlag{false};
    bool hasOrientedBox{false};
};

class GameObjectCollisionSnapshotReader final {
public:
    // Reads only scalar fields directly loaded by collisionCheckObjects().
    // Virtual methods (activated-by-player, rectangles, OBB pointers and
    // canTouchObject) deliberately remain supplied by a separately verified
    // original-object operation adapter.
    static bool read(const OriginalGameObjectBytes& bytes,
                     GameObjectCollisionSnapshot& output) noexcept {
        GameObjectCollisionSnapshot candidate{};
        std::uint8_t noTouch = 0;
        std::uint8_t noCollision = 0;
        std::uint8_t hasObb = 0;

        if (!readScalar(bytes, GameObjectCollisionField::ObjectType,
                        candidate.objectType) ||
            !readScalar(bytes, GameObjectCollisionField::ObjectRadius,
                        candidate.objectRadius) ||
            !readScalar(bytes, GameObjectCollisionField::NoTouchFlag, noTouch) ||
            !readScalar(bytes, GameObjectCollisionField::NoCollisionFlag, noCollision) ||
            !readScalar(bytes, GameObjectCollisionField::HasOrientedBox, hasObb)) {
            return false;
        }

        candidate.noTouchFlag = noTouch != 0;
        candidate.noCollisionFlag = noCollision != 0;
        candidate.hasOrientedBox = hasObb != 0;
        output = candidate;
        return true;
    }

private:
    template <typename T>
    static bool readScalar(const OriginalGameObjectBytes& bytes,
                           GameObjectCollisionField field, T& value) noexcept {
        static_assert(std::is_trivially_copyable_v<T>);
        const auto offset = offsetOf(field);
        if (!bytes.contains(offset, sizeof(T)))
            return false;
        std::memcpy(&value, bytes.data + offset, sizeof(T));
        return true;
    }
};

static_assert(offsetOf(GameObjectCollisionField::NoTouchFlag) == 0x28a);
static_assert(offsetOf(GameObjectCollisionField::ObjectRadius) == 0x374);
static_assert(offsetOf(GameObjectCollisionField::ObjectType) == 0x388);
static_assert(offsetOf(GameObjectCollisionField::HasOrientedBox) == 0x2e8);
static_assert(offsetOf(GameObjectCollisionField::NoCollisionFlag) == 0x3ba);

} // namespace falkana::gd22081::abi
