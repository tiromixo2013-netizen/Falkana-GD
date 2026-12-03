#include "CollisionPass.h"

#include <algorithm>

namespace falkana::gameplay {

PlayerBounds CollisionPass::playerBounds(Vec2 center, bool mini) noexcept {
    const double outerHalf = mini ? 9.0 : 15.0;
    return {
        Rect{center.x - outerHalf, center.y - outerHalf, outerHalf * 2.0, outerHalf * 2.0},
        Rect{center.x - 3.75, center.y - 3.75, 7.5, 7.5}
    };
}

bool CollisionPass::circleIntersectsRect(Vec2 center, double radius, const Rect& rect) noexcept {
    if (radius <= 0.0 || !rect.valid())
        return false;
    const double closestX = std::clamp(center.x, rect.x, rect.x + rect.width);
    const double closestY = std::clamp(center.y, rect.y, rect.y + rect.height);
    const double dx = center.x - closestX;
    const double dy = center.y - closestY;
    return dx * dx + dy * dy <= radius * radius;
}

bool CollisionPass::hazardContact(const Rect& playerOuter, const HazardShape& hazard) noexcept {
    if (!playerOuter.valid())
        return false;
    if (hazard.radius > 0.0)
        return circleIntersectsRect(hazard.center, hazard.radius, playerOuter);
    return ObjectCollision::intersects(playerOuter, hazard.bounds);
}

Rect CollisionPass::hazardFallbackBounds(Vec2 position, const Hitbox& hitbox) noexcept {
    if (hitbox.width > 0.0 && hitbox.height > 0.0)
        return {position.x + hitbox.offsetX, position.y + hitbox.offsetY,
                hitbox.width, hitbox.height};
    return {position.x - 3.0, position.y - 6.0, 6.0, 12.0};
}

Rect CollisionPass::coinBounds(Vec2 position, const Rect& loadedBounds) noexcept {
    if (!loadedBounds.valid())
        return {position.x - 22.0, position.y - 22.0, 44.0, 44.0};
    return {loadedBounds.x - 6.0, loadedBounds.y - 6.0,
            loadedBounds.width + 12.0, loadedBounds.height + 12.0};
}

Rect CollisionPass::portalBounds(Vec2 position, const Rect& loadedBounds) noexcept {
    const Rect base = loadedBounds.valid()
        ? loadedBounds
        : Rect{position.x - 20.0, position.y - 50.0, 40.0, 100.0};
    // Remastered expands the portal collision rectangle to catch a player
    // standing on the floor; preserve that separate gameplay margin.
    return {base.x - 8.0, base.y - 16.0,
            base.width + 16.0, base.height + 32.0};
}

bool CollisionPass::touchTriggerContact(const Rect& playerOuter, const Rect& triggerBounds,
                                        bool isTrigger, bool touchTriggered) noexcept {
    return isTrigger && touchTriggered && ObjectCollision::intersects(playerOuter, triggerBounds);
}

bool CollisionPass::solidContact(const Rect& playerOuter, const Rect& solidBounds) noexcept {
    return ObjectCollision::intersects(playerOuter, solidBounds);
}

} // namespace falkana::gameplay
