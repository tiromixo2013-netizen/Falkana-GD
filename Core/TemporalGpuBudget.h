#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>

namespace falkana::renderdata {

struct TemporalGpuExtent {
    int width{0};
    int height{0};
    std::uint64_t nominalBytes{0};
};

// Computes a safe common extent for a fixed number of RGBA8 temporal targets.
// This is a nominal payload estimate; Vulkan allocation/tile metadata is extra.
class TemporalGpuBudget {
public:
    static constexpr std::uint64_t kRgba8BytesPerPixel = 4;

    static bool fit(int requestedWidth, int requestedHeight,
                    std::size_t targetCount, std::size_t maxBytes,
                    TemporalGpuExtent& output) noexcept {
        output = {};
        if (requestedWidth <= 0 || requestedHeight <= 0 || targetCount == 0 ||
            maxBytes < kRgba8BytesPerPixel)
            return false;

        if (targetCount > UINT64_MAX / kRgba8BytesPerPixel)
            return false;
        const std::uint64_t bytesPerPixel =
            static_cast<std::uint64_t>(targetCount) * kRgba8BytesPerPixel;
        const std::uint64_t maxPixels =
            static_cast<std::uint64_t>(maxBytes) / bytesPerPixel;
        const std::uint64_t requestedPixels =
            static_cast<std::uint64_t>(requestedWidth) *
            static_cast<std::uint64_t>(requestedHeight);
        if (maxPixels == 0 || requestedPixels == 0)
            return false;

        int width = requestedWidth;
        int height = requestedHeight;
        if (requestedPixels > maxPixels) {
            const double scale = std::sqrt(
                static_cast<double>(maxPixels) / static_cast<double>(requestedPixels));
            width = std::max(1, static_cast<int>(
                std::floor(static_cast<double>(requestedWidth) * scale)));
            height = std::max(1, static_cast<int>(
                std::floor(static_cast<double>(requestedHeight) * scale)));

            while (static_cast<std::uint64_t>(width) *
                       static_cast<std::uint64_t>(height) > maxPixels) {
                if (width >= height && width > 1)
                    --width;
                else if (height > 1)
                    --height;
                else
                    return false;
            }
        }

        const std::uint64_t pixels =
            static_cast<std::uint64_t>(width) * static_cast<std::uint64_t>(height);
        output = {width, height, pixels * bytesPerPixel};
        return output.nominalBytes <= static_cast<std::uint64_t>(maxBytes);
    }
};

} // namespace falkana::renderdata
