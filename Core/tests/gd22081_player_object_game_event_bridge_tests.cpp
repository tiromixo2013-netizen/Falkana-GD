#include "Gd22081PlayerObjectGameEventBridge.h"

#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace {
struct Capture {
    std::uintptr_t layer{0};
    std::int32_t event{0};
    std::int32_t secondary{0};
    std::uint32_t mode{0};
    unsigned calls{0};
};

void captureEvent(void* context, std::uintptr_t layer, std::int32_t event,
                  std::int32_t secondary, std::uint32_t mode) noexcept {
    auto& out = *static_cast<Capture*>(context);
    out.layer = layer;
    out.event = event;
    out.secondary = secondary;
    out.mode = mode;
    ++out.calls;
}
}

int main() {
    using namespace falkana::gd22081::abi;
    static_assert(OriginalGameLayerEventMethodElfVa == 0x00889614);
    static_assert(OriginalGameLayerEventMethodSize == 1360);
    static_assert(OriginalGetEventKeyElfVa == 0x00864434);
    static_assert(OriginalToggleGroupTriggeredElfVa == 0x0085d5a4);
    static_assert(OriginalToggleGroupTriggeredSize == 108);
    static_assert(OriginalGameLayerToggleGroupVtableByteOffset == 0x4d8);
    static_assert(makeOriginalGameEventKey(3, 2) == 30002);
    static_assert(makeOriginalGameEventKey(0, 1) == 1);
    static_assert(makeOriginalGameEventKey(-1, 0) ==
                  std::bit_cast<std::int32_t>(0xffffd8f0u));
    std::array<std::byte, 0x0c20> object{};
    const std::uintptr_t layer = 0x123456789abcdef0ULL;
    const std::uint32_t mode = 3;
    std::memcpy(object.data() + offsetOf(PlayerObjectField::GameLayer), &layer, sizeof(layer));
    std::memcpy(object.data() + offsetOf(PlayerObjectField::PlayerMode), &mode, sizeof(mode));

    Capture capture{};
    const auto result = PlayerObjectGameEventBridge::dispatch(
        OriginalObjectBytes{object.data(), object.size()}, 7, 11, captureEvent, &capture);
    assert(result == GameEventDispatchResult::Dispatched);
    assert(capture.calls == 1);
    assert(capture.layer == layer);
    assert(capture.event == 7);
    assert(capture.secondary == 11);
    assert(capture.mode == mode);

    // Original routine returns without forwarding when the game layer is null.
    const std::uintptr_t nullLayer = 0;
    std::memcpy(object.data() + offsetOf(PlayerObjectField::GameLayer), &nullLayer, sizeof(nullLayer));
    assert(PlayerObjectGameEventBridge::dispatch(
        OriginalObjectBytes{object.data(), object.size()}, 1, 2, captureEvent, &capture)
        == GameEventDispatchResult::NoGameLayer);
    assert(capture.calls == 1);

    // A non-null layer requires a live bridge callback.
    std::memcpy(object.data() + offsetOf(PlayerObjectField::GameLayer), &layer, sizeof(layer));
    assert(PlayerObjectGameEventBridge::dispatch(
        OriginalObjectBytes{object.data(), object.size()}, 1, 2, nullptr)
        == GameEventDispatchResult::MissingCallback);

    assert(PlayerObjectGameEventBridge::dispatch(
        OriginalObjectBytes{object.data(), 0x0c18}, 1, 2, captureEvent, &capture)
        == GameEventDispatchResult::InvalidObjectBytes);
    return 0;
}
