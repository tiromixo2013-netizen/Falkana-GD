#pragma once

#include <cstdint>

namespace falkana::engine {

// Calls the complete Geometry Dash 2.2081 ARM64 GJBaseGameLayer::update(float)
// on a live original object. This is a compatibility execution path, not an
// Axmol-object cast or a replacement for the eventual source-level port.
class Gd22081OriginalGameplayBridge final {
public:
    static Gd22081OriginalGameplayBridge& instance() noexcept;

    // Bind only after the original game has constructed a real
    // GJBaseGameLayer/PlayLayer object. The module's GNU build-id is checked
    // against the inspected 2.2081 binary before the entrypoint is accepted.
    bool bind(void* originalLayer) noexcept;
    void unbind(void* originalLayer = nullptr) noexcept;
    bool isBound() const noexcept;
    bool update(float delta) noexcept;
    std::uint64_t updateCount() const noexcept;

private:
    Gd22081OriginalGameplayBridge() = default;
    struct State;
    State* state() noexcept;
    const State* state() const noexcept;
};

// Host hook API. Call bind after the original PlayLayer has completed init;
// call unbind before its original object is destroyed.
extern "C" int falkanaBindOriginalGdBaseGameLayer(void* originalLayer);
extern "C" void falkanaUnbindOriginalGdBaseGameLayer(void* originalLayer);

} // namespace falkana::engine
