#include "Gd22081TileLocalMemoryPolicy.h"
using namespace falkana::engine;
int main() {
    constexpr Gd22081TileCapabilities capable{true, true, true};
    constexpr Gd22081TileCapabilities noMerge{true, true, false};
    static_assert(Gd22081TileLocalMemoryPolicy::classify(
        Gd22081DataLifetime::SameRenderPass, Gd22081TileAccess::SamePixel, capable) ==
        Gd22081StorageClass::TileLocalCandidate);
    static_assert(Gd22081TileLocalMemoryPolicy::classify(
        Gd22081DataLifetime::SameRenderPass, Gd22081TileAccess::SamePixel, noMerge) ==
        Gd22081StorageClass::PersistentGpuImage);
    static_assert(Gd22081TileLocalMemoryPolicy::classify(
        Gd22081DataLifetime::PreviousFrame, Gd22081TileAccess::ArbitraryReprojection, capable) ==
        Gd22081StorageClass::PersistentGpuImage);
    static_assert(Gd22081TileLocalMemoryPolicy::classify(
        Gd22081DataLifetime::SameRenderPass, Gd22081TileAccess::NeighborPixels, capable) ==
        Gd22081StorageClass::TileLocalCandidate);
    constexpr Gd22081TileCapabilities noApron{true, false, true};
    static_assert(Gd22081TileLocalMemoryPolicy::classify(
        Gd22081DataLifetime::SameRenderPass, Gd22081TileAccess::NeighborPixels, noApron) ==
        Gd22081StorageClass::PersistentGpuImage);
    static_assert(Gd22081TileLocalMemoryPolicy::isTemporalHistoryPersistent());
    return 0;
}
