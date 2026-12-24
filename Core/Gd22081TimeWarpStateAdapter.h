#pragma once

#include <cstddef>
#include <cstdint>

namespace falkana::gd22081::abi {

// Byte view of a verified live GJBaseGameLayer object. Offsets are taken
// from GJBaseGameLayer::updateTimeWarp(float) in the 2.2081 ARM64 ELF.
struct GJBaseGameLayerMutableBytes final {
    std::byte* data{nullptr};
    std::size_t size{0};

    static constexpr std::size_t timewarpOffset = 0x330;
    static constexpr std::size_t secondaryTimewarpOffset = 0x334;

    bool contains(std::size_t offset, std::size_t width) const noexcept {
        return data != nullptr && offset <= size && width <= size - offset;
    }
};

struct Gd22081TimeWarpResult final {
    float appliedTimewarp{0.0f};
    bool clamped{false};
    // The original function makes a virtual call when the applied value is
    // exactly 1.0. Its target is intentionally exposed, not guessed here.
    bool originalUnityVirtualCallRequired{false};
};

class Gd22081TimeWarpStateAdapter final {
public:
    static constexpr float minimumAcceptedTimewarp = 0.1f;
    static constexpr float maximumAcceptedTimewarp = 2.0f;

    // Source-level port of GJBaseGameLayer::updateTimeWarp(float), ELF VA
    // 0x854904, for the two verified scalar stores. The caller remains
    // responsible for the separate original virtual call when requested.
    static bool apply(const GJBaseGameLayerMutableBytes& layer,
                      float requestedTimewarp,
                      Gd22081TimeWarpResult& output) noexcept;
};

} // namespace falkana::gd22081::abi
