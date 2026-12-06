#pragma once
#include <cstdint>
namespace falkana::engine {
// Classifies transient tile-local candidates for motion/depth generated and
// consumed within one render pass. This policy never treats GMEM as history.
enum class Gd22081AuxData : std::uint8_t { Motion, LinearDepth, PreviousMotion, PreviousDepth };
enum class Gd22081AuxLifetime : std::uint8_t { SameSubpass, SameRenderPass, NextPass, NextFrame };
enum class Gd22081AuxRead : std::uint8_t { SamePixel, NeighborPixels, ReprojectedCoordinate };
enum class Gd22081AuxStorage : std::uint8_t { TileLocalCandidate, PersistentGpuImage };
struct Gd22081AuxTileCaps {
    bool localRead{false};
    bool tileApron{false};
    bool renderPassMergeConfirmed{false};
};
class Gd22081MotionDepthStoragePolicy final {
public:
    static constexpr Gd22081AuxStorage classify(
        Gd22081AuxData data, Gd22081AuxLifetime lifetime,
        Gd22081AuxRead read, const Gd22081AuxTileCaps& caps) noexcept {
        if (lifetime == Gd22081AuxLifetime::NextFrame ||
            lifetime == Gd22081AuxLifetime::NextPass ||
            data == Gd22081AuxData::PreviousMotion ||
            data == Gd22081AuxData::PreviousDepth)
            return Gd22081AuxStorage::PersistentGpuImage;
        if (!caps.localRead || !caps.renderPassMergeConfirmed)
            return Gd22081AuxStorage::PersistentGpuImage;
        if (read == Gd22081AuxRead::SamePixel)
            return Gd22081AuxStorage::TileLocalCandidate;
        if (read == Gd22081AuxRead::NeighborPixels && caps.tileApron)
            return Gd22081AuxStorage::TileLocalCandidate;
        return Gd22081AuxStorage::PersistentGpuImage;
    }
};
} // namespace falkana::engine
