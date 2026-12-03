#pragma once

#include "ObjectCollision.h"

namespace falkana::gameplay {

struct PlayerBounds {\n    Rect outer{};\n    Rect inner{};\n};\n\nstruct HazardShape {
    Vec2 center{};
    double radius{0.0};
    Rect bounds{};
};

class CollisionPass final {
public:
    static bool circleIntersectsRect(Vec2 center, double radius, const Rect& rect) noexcept;
    static bool hazardContact(const Rect& playerOuter, const HazardShape& hazard) noexcept;
    static Rect hazardFallbackBounds(Vec2 position, const Hitbox& hitbox) noexcept;
    static bool touchTriggerContact(const Rect& playerOuter, const Rect& triggerBounds,
                                    bool isTrigger, bool touchTriggered) noexcept;
    static bool solidContact(const Rect& playerOuter, const Rect& solidBounds) noexcept;
};

} // namespace falkana::gameplay
