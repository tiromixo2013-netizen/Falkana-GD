#pragma once

#include "ObjectCollision.h"

namespace falkana::gameplay {

struct PlayerBounds {
    Rect outer{};
    Rect inner{};
};

struct HazardShape {
    Vec2 center{};
    double radius{0.0};
    Rect bounds{};
};

class CollisionPass final {
public:
    static PlayerBounds playerBounds(Vec2 center, bool mini) noexcept;
    static bool circleIntersectsRect(Vec2 center, double radius, const Rect& rect) noexcept;
    static bool hazardContact(const Rect& playerOuter, const HazardShape& hazard) noexcept;
    static Rect hazardFallbackBounds(Vec2 position, const Hitbox& hitbox) noexcept;
    static Rect coinBounds(Vec2 position, const Rect& loadedBounds) noexcept;
    static Rect portalBounds(Vec2 position, const Rect& loadedBounds) noexcept;
    static bool touchTriggerContact(const Rect& playerOuter, const Rect& triggerBounds,
                                    bool isTrigger, bool touchTriggered) noexcept;
    static bool solidContact(const Rect& playerOuter, const Rect& solidBounds) noexcept;
};

} // namespace falkana::gameplay
