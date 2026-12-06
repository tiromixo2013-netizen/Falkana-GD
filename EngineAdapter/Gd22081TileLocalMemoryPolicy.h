#pragma once
#include <cstdint>
namespace falkana::engine {
enum class Gd22081DataLifetime : std::uint8_t { SameSubpass, SameRenderPass, LaterRenderPass, PreviousFrame };
enum class Gd22081TileAccess : std::uint8_t { SamePixel, NeighborPixels, ArbitraryReprojection };
enum class Gd22081StorageClass : std::uint8_t { TileLocalCandidate, PersistentGpuImage };
struct Gd22081TileCapabilities {
    bool localReadSupported{false};
    bool qcomTileApronSupported{false};
    bool renderPassMergeConfirmed{false};
};
class Gd22081TileLocalMemoryPolicy final {
public:
    static constexpr Gd22081StorageClass classify(
        Gd22081DataLifetime lifetime, Gd22081TileAccess access,
        const Gd22081TileCapabilities& caps) noexcept {
        if (lifetime == Gd22081DataLifetime::PreviousFrame ||
            lifetime == Gd22081DataLifetime::LaterRenderPass)
            return Gd22081StorageClass::PersistentGpuImage;
        if (!caps.renderPassMergeConfirmed || !caps.localReadSupported)
            return Gd22081StorageClass::PersistentGpuImage;
        if (access == Gd22081TileAccess::SamePixel)
            return Gd22081StorageClass::TileLocalCandidate;
        if (access == Gd22081TileAccess::NeighborPixels && caps.qcomTileApronSupported)
            return Gd22081StorageClass::TileLocalCandidate;
        return Gd22081StorageClass::PersistentGpuImage;
    }
    static constexpr bool isTemporalHistoryPersistent() noexcept {
        return classify(Gd22081DataLifetime::PreviousFrame,
            Gd22081TileAccess::ArbitraryReprojection, {true, true, true}) ==
            Gd22081StorageClass::PersistentGpuImage;
    }
};
} // namespace falkana::engine
