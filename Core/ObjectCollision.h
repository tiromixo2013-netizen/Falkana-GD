#pragma once

namespace falkana::gameplay {

struct Vec2 {
    double x{0.0};
    double y{0.0};
};

struct Rect {
    double x{0.0};
    double y{0.0};
    double width{0.0};
    double height{0.0};
    bool valid() const noexcept { return width > 0.0 && height > 0.0; }
};

struct Hitbox {
    double width{0.0};
    double height{0.0};
    double offsetX{0.0};
    double offsetY{0.0};
};

struct ObjectTransform {
    Vec2 position{};
    double scaleX{1.0};
    double scaleY{1.0};
    double rotationDegrees{0.0};
    bool flippedX{false};
    bool flippedY{false};
};

struct CollisionEligibility {
    bool noTouch{false};
    bool pixelArt{false};
    bool decoration{false};
    bool special{false};
    bool letterBlock{false};
    bool passableDecoration{false};
    bool trigger{false};
    bool touchTriggered{false};
};

class ObjectCollision final {
public:
    static bool wantsBounds(const CollisionEligibility&) noexcept;
    static Rect transformHitbox(const Hitbox&, const ObjectTransform&) noexcept;
    static bool intersects(const Rect&, const Rect&) noexcept;
    static double slopeY(const Rect&, double playerX, bool uphill, bool hazard, bool ceiling) noexcept;
};

} // namespace falkana::gameplay
