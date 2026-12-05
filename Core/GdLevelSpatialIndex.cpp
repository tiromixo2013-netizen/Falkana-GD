#include "GdLevelSpatialIndex.h"
#include "LevelSectionWindow.h"
#include <cmath>
#include <limits>
#include <vector>

namespace falkana::gameplay {
GdLevelSpatialIndex::GdLevelSpatialIndex(double sectionWidth) noexcept
    : sectionWidth_(sectionWidth), index_(sectionWidth) {}

bool GdLevelSpatialIndex::build(std::span<const GdLevelObject> objects) {
    built_ = false;
    objectCount_ = objects.size();
    if (!index_.valid())
        return false;
    std::vector<double> positions;
    positions.reserve(objects.size());
    for (const auto& object : objects) {
        const auto x = object.x();
        positions.push_back(x ? *x : std::numeric_limits<double>::quiet_NaN());
    }
    index_.build(positions);
    built_ = true;
    return true;
}

bool GdLevelSpatialIndex::queryCollisionCandidates(
    double playerX, double collisionBehind, double collisionAhead,
    std::vector<std::size_t>& output) const {
    if (!built_ || !std::isfinite(playerX))
        return false;
    const auto plan = LevelSectionWindow::build(
        playerX, playerX, playerX, sectionWidth_, index_.sectionCount(),
        0, collisionBehind, collisionAhead);
    if (!plan.valid)
        return false;
    return LevelSectionWindow::appendCollisionCandidates(plan, index_, output);
}

bool GdLevelSpatialIndex::valid() const noexcept {
    return built_ && index_.valid();
}
std::size_t GdLevelSpatialIndex::objectCount() const noexcept { return objectCount_; }
std::size_t GdLevelSpatialIndex::sectionCount() const noexcept { return index_.sectionCount(); }
} // namespace falkana::gameplay
