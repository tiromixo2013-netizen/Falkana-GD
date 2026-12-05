#pragma once

#include "GdLevelObjectStream.h"
#include "ObjectSectionIndex.h"

#include <cstddef>
#include <span>
#include <vector>

namespace falkana::gameplay {

// Reusable spatial index over the immutable object order of a decoded GD level.
// Queries use the current player world-X, independently of camera visibility.
class GdLevelSpatialIndex final {
public:
    explicit GdLevelSpatialIndex(double sectionWidth = 100.0) noexcept;
    bool build(std::span<const GdLevelObject> objects);
    // Reuses pre-extracted X coordinates so parallel level preprocessing is not repeated.
    bool buildFromXPositions(std::span<const double> objectXPositions);
    bool queryCollisionCandidates(double playerX, double collisionBehind,
                                  double collisionAhead,
                                  std::vector<std::size_t>& output) const;
    bool queryRenderCandidates(double cameraLeft, double cameraRight,
                               std::size_t renderPaddingSections,
                               std::vector<std::size_t>& output) const;
    bool valid() const noexcept;
    std::size_t objectCount() const noexcept;
    std::size_t sectionCount() const noexcept;
    std::size_t estimatedStorageBytes() const noexcept;
private:
    double sectionWidth_;
    ObjectSectionIndex index_;
    std::size_t objectCount_{0};
    bool built_{false};
};

} // namespace falkana::gameplay
