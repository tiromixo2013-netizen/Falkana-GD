#include "ObjectCollision.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>

namespace falkana::gameplay {

bool ObjectCollision::wantsBounds(const CollisionEligibility& e) noexcept {
    if (e.noTouch || e.pixelArt || e.decoration || e.special || e.letterBlock || e.passableDecoration)
        return false;
    if (e.trigger)
        return e.touchTriggered;
    return true;
}

Rect ObjectCollision::transformHitbox(const Hitbox& hb, const ObjectTransform& t) noexcept {
    if (hb.width <= 0.0 || hb.height <= 0.0)
        return {};
    const double sx = t.scaleX * (t.flippedX ? -1.0 : 1.0);
    const double sy = t.scaleY * (t.flippedY ? -1.0 : 1.0);
    const double radians = t.rotationDegrees * 0.017453292519943295769;
    const double c = std::cos(radians);
    const double s = std::sin(radians);
    const std::array<Vec2, 4> corners{{
        {hb.offsetX, hb.offsetY},
        {hb.offsetX + hb.width, hb.offsetY},
        {hb.offsetX, hb.offsetY + hb.height},
        {hb.offsetX + hb.width, hb.offsetY + hb.height}
    }};
    double minX = std::numeric_limits<double>::infinity();
    double minY = std::numeric_limits<double>::infinity();
    double maxX = -std::numeric_limits<double>::infinity();
    double maxY = -std::numeric_limits<double>::infinity();
    for (const auto& p : corners) {
        const double x = p.x * sx;
        const double y = p.y * sy;
        const double worldX = t.position.x + x * c - y * s;
        const double worldY = t.position.y + x * s + y * c;
        minX = std::min(minX, worldX);
        minY = std::min(minY, worldY);
        maxX = std::max(maxX, worldX);
        maxY = std::max(maxY, worldY);
    }
    return {minX, minY, maxX - minX, maxY - minY};
}

bool ObjectCollision::intersects(const Rect& a, const Rect& b) noexcept {
    if (!a.valid() || !b.valid())
        return false;
    return a.x < b.x + b.width && a.x + a.width > b.x &&
           a.y < b.y + b.height && a.y + a.height > b.y;
}

double ObjectCollision::slopeY(const Rect& r, double playerX, bool uphill, bool hazard, bool ceiling) noexcept {
    if (!r.valid())
        return r.y;
    const double left = r.x;
    const double right = r.x + r.width;
    const double bottom = r.y;
    const double top = r.y + r.height;
    const double ratio = r.height / r.width;
    double result = 0.0;
    if (left < playerX) {
        const double distanceFromRight = playerX - right;
        result = uphill ? top + distanceFromRight * ratio : bottom - distanceFromRight * ratio;
    } else {
        const double distanceFromLeft = left - playerX;
        result = !uphill ? top + distanceFromLeft * ratio : bottom - distanceFromLeft * ratio;
    }
    if (hazard)
        result += ceiling ? 4.0 : -4.0;
    return result;
}

} // namespace falkana::gameplay
