#pragma once

#include "Gd22081PlayerObjectFieldOffsets.h"

#include <bit>
#include <cstdint>
#include <cstring>

namespace falkana::gd22081::abi {

// Verified original Geometry Dash 2.2081 ELF metadata:
// GJBaseGameLayer::gameEventTriggered(GJGameEvent, int, int)
// ELF virtual address 0x00889614, symbol size 1360 bytes.
// This is an audit identity only; it is not called directly by Falkana.
inline constexpr std::uintptr_t OriginalGameLayerEventMethodElfVa = 0x00889614;
inline constexpr std::size_t OriginalGameLayerEventMethodSize = 1360;
inline constexpr std::uintptr_t OriginalGetEventKeyElfVa = 0x00864434;
inline constexpr std::uintptr_t OriginalToggleGroupTriggeredElfVa = 0x0085d5a4;
inline constexpr std::size_t OriginalToggleGroupTriggeredSize = 108;
inline constexpr std::size_t OriginalGameLayerToggleGroupVtableByteOffset = 0x4d8;

// Exact 32-bit arithmetic from getEventKey(int, int):
//   result = secondary * 10000 + playerMode
// Return the bit pattern so overflow matches ARM64 W-register arithmetic
// without invoking signed-overflow undefined behavior in C++.
constexpr std::int32_t makeOriginalGameEventKey(std::int32_t secondary,
                                                 std::int32_t playerMode) noexcept {
    const auto bits = static_cast<std::uint32_t>(secondary) * 10000u +
                      static_cast<std::uint32_t>(playerMode);
    return std::bit_cast<std::int32_t>(bits);
}


// Exact, bounded port of PlayerObject::gameEventTriggered(int, int) from
// Geometry Dash 2.2081 ARM64:
//   layer = *(GJBaseGameLayer**)(this + 0xc18)
//   if (layer != nullptr)
//     layer->gameEventTriggered(event, secondary, *(uint32_t*)(this + 0x384))
// This forwards to a caller-supplied original-layer bridge. It deliberately
// does not cast the original layer pointer to an Axmol node.
enum class GameEventDispatchResult : std::uint8_t {
    InvalidObjectBytes,
    NoGameLayer,
    MissingCallback,
    Dispatched,
};

using OriginalGameEventCallback = void (*)(void* context,
                                           std::uintptr_t originalGameLayer,
                                           std::int32_t event,
                                           std::int32_t secondary,
                                           std::uint32_t playerMode) noexcept;

class PlayerObjectGameEventBridge final {
public:
    static GameEventDispatchResult dispatch(
        const OriginalObjectBytes& bytes,
        std::int32_t event,
        std::int32_t secondary,
        OriginalGameEventCallback callback,
        void* context = nullptr) noexcept {
        std::uintptr_t gameLayer = 0;
        std::uint32_t playerMode = 0;
        if (!read(bytes, PlayerObjectField::GameLayer, gameLayer) ||
            !read(bytes, PlayerObjectField::PlayerMode, playerMode)) {
            return GameEventDispatchResult::InvalidObjectBytes;
        }

        if (gameLayer == 0) {
            return GameEventDispatchResult::NoGameLayer;
        }
        if (callback == nullptr) {
            return GameEventDispatchResult::MissingCallback;
        }

        callback(context, gameLayer, event, secondary, playerMode);
        return GameEventDispatchResult::Dispatched;
    }

private:
    template <typename T>
    static bool read(const OriginalObjectBytes& bytes,
                     PlayerObjectField field, T& output) noexcept {
        if (!bytes.contains(field, sizeof(T))) {
            return false;
        }
        std::memcpy(&output, bytes.data + offsetOf(field), sizeof(T));
        return true;
    }
};

} // namespace falkana::gd22081::abi
