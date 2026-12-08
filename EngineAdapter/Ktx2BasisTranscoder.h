#pragma once

#include "TextureFormatPolicy.h"

#include <cstdint>
#include <span>
#include <string>
#include <vector>

namespace falkana::engine {

struct Ktx2Subresource {
    std::uint32_t level{0};
    std::uint32_t layer{0};
    std::uint32_t face{0};
    std::uint32_t width{0};
    std::uint32_t height{0};
    std::vector<std::uint8_t> bytes;
};

struct Ktx2TranscodedImage {
    TextureFormat targetFormat{TextureFormat::RGBA8};
    bool srgb{false};
    std::uint32_t width{0};
    std::uint32_t height{0};
    std::uint32_t levels{0};
    std::uint32_t layers{0};
    std::uint32_t faces{0};
    std::vector<Ktx2Subresource> subresources;
};

// CPU-side Basis Universal KTX2 transcoder. Call from a bounded worker queue,
// not from the render thread. Vulkan upload is a separate resource-store step.
class Ktx2BasisTranscoder final {
public:
    static constexpr std::uint32_t kMaxDimension = 8192;
    static constexpr std::size_t kMaxSourceBytes = 64u * 1024u * 1024u;
    static constexpr std::size_t kMaxOutputBytes = 64u * 1024u * 1024u;

    static bool transcode(std::span<const std::uint8_t> source,
                          TextureFormat target,
                          Ktx2TranscodedImage& output,
                          std::string* error = nullptr);
};

} // namespace falkana::engine
