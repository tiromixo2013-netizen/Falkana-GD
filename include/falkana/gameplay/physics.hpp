#pragma once

#include "falkana/runtime/worker_pool.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <functional>
#include <limits>
#include <optional>
#include <vector>

namespace falkana::gameplay {
struct Vec2 {
    float x{}, y{};
    constexpr Vec2 operator+(Vec2 r) const noexcept { return {x+r.x,y+r.y}; }
    constexpr Vec2 operator-(Vec2 r) const noexcept { return {x-r.x,y-r.y}; }
    constexpr Vec2 operator*(float s) const noexcept { return {x*s,y*s}; }
};
struct Aabb {
    Vec2 min, max;
    [[nodiscard]] bool valid() const noexcept;
    [[nodiscard]] bool overlaps(const Aabb&) const noexcept;
};
struct Obb {
    Vec2 center, halfExtent;
    float rotationRadians{};
    [[nodiscard]] bool overlaps(const Obb&) const noexcept;
    [[nodiscard]] Aabb bounds() const noexcept;
};
enum class PlayerMode : std::uint8_t { Cube, Ship, Ball, Ufo, Wave, Robot, Spider, Swing, Platformer };
struct MotionTuning {
    // Must be populated from recovered constants before claiming original-game parity.
    float gravityAcceleration{0.0f};
    float horizontalSpeed{0.0f};
    float maxVerticalSpeed{std::numeric_limits<float>::infinity()};
    float maxDeltaSeconds{1.0f/30.0f};
    float maxSubstepSeconds{1.0f/240.0f};
};
struct PlayerState {
    Vec2 position{}, previousPosition{}, velocity{}, frameDisplacement{};
    Vec2 halfExtent{5.0f,5.0f};
    float gravityDirection{-1.0f}, timeScale{1.0f};
    float horizontalSpeedScale{1.0f}, verticalAccelerationScale{1.0f};
    PlayerMode mode{PlayerMode::Cube};
    bool active{true}, grounded{}, ceilingContact{}, leftContact{}, rightContact{}, gravityEnabled{true};
};
struct CollisionBody { std::uint32_t id{}; Aabb bounds{}; bool enabled{true}, solid{true}; };
enum class ContactSide : std::uint8_t { None, Bottom, Top, Left, Right };
struct Contact { std::uint32_t bodyId{}; ContactSide side{ContactSide::None}; Vec2 normal{}; float penetration{}; };

class PlayerMotionSystem {
public:
    using JumpUpdate = std::function<void(PlayerState&,float)>;
    using MoveUpdate = std::function<void(PlayerState&,float)>;
    explicit PlayerMotionSystem(MotionTuning tuning = {});
    void setJumpUpdate(JumpUpdate callback);
    void setMoveUpdate(MoveUpdate callback);
    // Preserves the recovered call order; unknown game constants remain injected.
    void update(PlayerState& player, float frameDelta) const;
private:
    MotionTuning tuning_;
    JumpUpdate jumpUpdate_;
    MoveUpdate moveUpdate_;
    void integrateSubstep(PlayerState&,float) const;
};

class CollisionSystem {
public:
    [[nodiscard]] static std::optional<Contact> detectAabb(const Aabb&,const CollisionBody&) noexcept;
    static void resolve(PlayerState&,const Contact&) noexcept;
    // Broadphase detection may run on immutable body snapshots in parallel. Results
    // are compacted in original body order; contact resolution remains serial.
    // Builds immutable world-space AABB snapshots from independent OBB inputs.
    // Output indices always match input indices, including on the serial path.
    [[nodiscard]] static std::vector<Aabb> buildAabbSnapshot(
        const std::vector<Obb>& objects,
        runtime::WorkerPool* workers = nullptr,
        std::size_t minimumParallelObjects = 128U);
    [[nodiscard]] static std::vector<Contact> query(
        const Aabb&, const std::vector<CollisionBody>&,
        runtime::WorkerPool* workers = nullptr,
        std::size_t minimumParallelBodies = 256U);
};
} // namespace falkana::gameplay
