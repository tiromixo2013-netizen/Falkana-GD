#include "Gd22081MotionDepthStoragePolicy.h"
using namespace falkana::engine;
int main() {
 constexpr Gd22081AuxTileCaps capable{true,true,true};
 constexpr Gd22081AuxTileCaps noMerge{true,true,false};
 static_assert(Gd22081MotionDepthStoragePolicy::classify(
  Gd22081AuxData::Motion,Gd22081AuxLifetime::SameRenderPass,
  Gd22081AuxRead::SamePixel,capable)==Gd22081AuxStorage::TileLocalCandidate);
 static_assert(Gd22081MotionDepthStoragePolicy::classify(
  Gd22081AuxData::LinearDepth,Gd22081AuxLifetime::SameSubpass,
  Gd22081AuxRead::SamePixel,noMerge)==Gd22081AuxStorage::PersistentGpuImage);
 static_assert(Gd22081MotionDepthStoragePolicy::classify(
  Gd22081AuxData::Motion,Gd22081AuxLifetime::NextFrame,
  Gd22081AuxRead::ReprojectedCoordinate,capable)==Gd22081AuxStorage::PersistentGpuImage);
 static_assert(Gd22081MotionDepthStoragePolicy::classify(
  Gd22081AuxData::PreviousDepth,Gd22081AuxLifetime::SameRenderPass,
  Gd22081AuxRead::SamePixel,capable)==Gd22081AuxStorage::PersistentGpuImage);
 static_assert(Gd22081MotionDepthStoragePolicy::classify(
  Gd22081AuxData::LinearDepth,Gd22081AuxLifetime::SameRenderPass,
  Gd22081AuxRead::NeighborPixels,capable)==Gd22081AuxStorage::TileLocalCandidate);
 constexpr Gd22081AuxTileCaps noApron{true,false,true};
 static_assert(Gd22081MotionDepthStoragePolicy::classify(
  Gd22081AuxData::Motion,Gd22081AuxLifetime::SameRenderPass,
  Gd22081AuxRead::NeighborPixels,noApron)==Gd22081AuxStorage::PersistentGpuImage);
 return 0;
}
