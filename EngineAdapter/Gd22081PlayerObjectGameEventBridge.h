#pragma once

#include "Gd22081PlayerObjectFieldOffsets.h"

#include <cstdint>
#include <cstring>

namespace falkana::gd22081::abi {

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
