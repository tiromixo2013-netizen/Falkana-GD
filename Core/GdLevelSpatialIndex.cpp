#include "GdLevelSpatialIndex.h"
#include "LevelSectionWindow.h"
#include "CoreWorkDistributor.h"
#include <cmath>
#include <algorithm>
#include <limits>
#include <vector>

namespace falkana::gameplay {
GdLevelSpatialIndex::GdLevelSpatialIndex(double sectionWidth) noexcept
    : sectionWidth_(sectionWidth), index_(sectionWidth) {}

bool GdLevelSpatialIndex::build(std::span<const GdLevelObject> objects) {
    std::vector<double> positions;
    positions.resize(objects.size());
    core::CoreWorkDistributor::parallelFor(objects.size(), [&](std::size_t i) {
        const auto x = objects[i].x();
        positions[i] = x ? *x : std::numeric_limits<double>::quiet_NaN();
    });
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

bool GdLevelSpatialIndex::queryCollisionCandidates(
    const Rect& playerBounds, double sweepDeltaX, double broadPhasePadding,
    double maxObjectReach, std::vector<std::size_t>& output) const {
    if (!built_ || !playerBounds.valid() ||
        !std::isfinite(playerBounds.x) || !std::isfinite(playerBounds.width) ||
        !std::isfinite(sweepDeltaX) || !std::isfinite(broadPhasePadding) ||
        !std::isfinite(maxObjectReach) || broadPhasePadding < 0.0 ||
        maxObjectReach < 0.0)
        return false;

    const double playerLeft = playerBounds.x;
    const double playerRight = playerBounds.x + playerBounds.width;
    if (!std::isfinite(playerRight))
        return false;

    // Object origins may lie outside the player bounds on either side while
    // their hitboxes still overlap the swept player bounds.
    const double sweptLeft = playerLeft + std::min(0.0, sweepDeltaX) -
                             broadPhasePadding - maxObjectReach;
    const double sweptRight = playerRight + std::max(0.0, sweepDeltaX) +
                              broadPhasePadding + maxObjectReach;
    if (!std::isfinite(sweptLeft) || !std::isfinite(sweptRight) ||
        sweptRight < sweptLeft)
        return false;

    const double playerCenter = playerLeft + playerBounds.width * 0.5;
    const double behind = playerCenter - sweptLeft;
    const double ahead = sweptRight - playerCenter;
    if (!std::isfinite(playerCenter) || behind < 0.0 || ahead < 0.0)
        return false;

    return queryCollisionCandidates(playerCenter, behind, ahead, output);
}

bool GdLevelSpatialIndex::valid() const noexcept {
    return built_ && index_.valid();
}
std::size_t GdLevelSpatialIndex::objectCount() const noexcept { return objectCount_; }
std::size_t GdLevelSpatialIndex::sectionCount() const noexcept { return index_.sectionCount(); }
} // namespace falkana::gameplay
