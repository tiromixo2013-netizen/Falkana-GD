#include "GdLevelSpatialIndex.h"
#include "LevelSectionWindow.h"
#include <cmath>
#include <limits>
#include <vector>

namespace falkana::gameplay {
GdLevelSpatialIndex::GdLevelSpatialIndex(double sectionWidth) noexcept
    : sectionWidth_(sectionWidth), index_(sectionWidth) {}

bool GdLevelSpatialIndex::build(std::span<const GdLevelObject> objects) {
    std::vector<double> positions;
    positions.reserve(objects.size());
    for (const auto& object : objects) {
        const auto x = object.x();
        positions.push_back(x ? *x : std::numeric_limits<double>::quiet_NaN());
    }
    return buildFromXPositions(positions);
}

bool GdLevelSpatialIndex::buildFromXPositions(
    std::span<const double> objectXPositions) {
    built_ = false;
    objectCount_ = objectXPositions.size();
    if (!index_.valid())
        return false;
    index_.build(objectXPositions);
    // ObjectSectionIndex may reject pathological sparse coordinates by
    // clearing its count. Do not publish a partially valid spatial index.
    if (index_.objectCount() != objectXPositions.size())
        return false;
    built_ = true;
    return true;
}

bool GdLevelSpatialIndex::queryRenderCandidates(
    double cameraLeft, double cameraRight, std::size_t renderPaddingSections,
    std::vector<std::size_t>& output) const {
    if (!built_)
        return false;
    const auto plan = LevelSectionWindow::build(
        cameraLeft, cameraRight, 0.0, sectionWidth_, index_.sectionCount(),
        renderPaddingSections, 0.0, 0.0);
    if (!plan.valid)
        return false;
    return LevelSectionWindow::appendRenderCandidates(plan, index_, output);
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
std::size_t GdLevelSpatialIndex::estimatedStorageBytes() const noexcept {
    return index_.estimatedStorageBytes();
}
} // namespace falkana::gameplay
