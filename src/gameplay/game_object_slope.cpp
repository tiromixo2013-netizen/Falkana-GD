#include "falkana/gameplay/game_object_slope.hpp"

#include <cmath>

namespace falkana::gameplay {

bool GameObjectSlopePort::slopeWallLeft(std::uint32_t slopeType) noexcept {
    return (slopeType - 2U) < 3U || slopeType == 6U;
}

bool GameObjectSlopePort::slopeFloorTop(std::uint32_t slopeType) noexcept {
    return (slopeType - 5U) < 2U || (slopeType & 0xFFFFFFFDU) == 1U;
}

double GameObjectSlopePort::slopeYPos(
    const GameObjectSlopeGeometry& geometry, float x) noexcept {
    // The original executes FDIV in S registers, then FCVT to D.
    const float slopeFloat = geometry.boxOffset.y / geometry.boxOffset.x;
    const double slope = static_cast<double>(slopeFloat);
    const double xValue = static_cast<double>(x);
    const double minX = static_cast<double>(geometry.objectRect.origin.x);
    const double maxX = static_cast<double>(geometry.objectRect.origin.x + geometry.objectRect.size.x);
    const double minY = static_cast<double>(geometry.objectRect.origin.y);
    const double maxY = static_cast<double>(geometry.objectRect.origin.y + geometry.objectRect.size.y);

    double y{};
    if (minX < xValue) {
        const double delta = xValue - maxX;
        if (geometry.orientationFlag)
            y = std::fma(slope, delta, maxY);
        else
            y = std::fma(-slope, delta, minY);
    } else {
        const double delta = minX - xValue;
        if (geometry.orientationFlag)
            y = std::fma(-slope, delta, minY);
        else
            y = std::fma(slope, delta, maxY);
    }

    if (geometry.applyFloorTopCorrection)
        y += geometry.floorTop ? -4.0 : 4.0;
    return y;
}

double GameObjectSlopePort::slopeYPosForRect(
    const GameObjectSlopeGeometry& geometry, const GameObjectRect& queryRect) noexcept {
    // ARM64 overload chooses minX when orientationFlag != floorTop.
    const bool useMinX = geometry.orientationFlag != geometry.floorTop;
    const float queryMinX = queryRect.origin.x;
    const float queryMaxX = queryRect.origin.x + queryRect.size.x;
    return slopeYPos(geometry, useMinX ? queryMinX : queryMaxX);
}

} // namespace falkana::gameplay
