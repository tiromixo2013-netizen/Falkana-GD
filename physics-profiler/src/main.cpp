#include <Geode/Geode.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/GJEffectManager.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <Geode/modify/GameToolbox.hpp>
#include <Geode/modify/GameObject.hpp>

#include <array>
#include <atomic>
#include <chrono>
#include <cstdint>

using namespace geode::prelude;

namespace {

enum class Stage : std::size_t {
    LayerUpdate,
    ModifiedDelta,
    ProcessCommands,
    MoveActionsStep,
    AreaActions,
    AreaEffects,
    PrepareMoveActions,
    PostMoveActions,
    CheckCollisions,
    PlayerUpdate,
    PlayerUpdateMove,
    PlayerUpdateJump,
    DynamicObjectActions,
    TransformActions,
    RotationActions,
    MoveActions,
    PlayerFollowActions,
    AdvancedFollowActions,
    FollowActions,
    MoveObjectsSilent,
    RotateObject,
    AreaFadeGroupAction,
    AreaTintGroupAction,
    AreaRotateGroupAction,
    AreaTransformGroupAction,
    TransformAreaObjects,
    EnterEasingValue,
    RGBColorBlend,
    HSVColorTransform,
    ObjectRect,
    OrientedBoxUpdate,
    Count
};

constexpr std::array<char const*, static_cast<std::size_t>(Stage::Count)> kNames = {
    "GJBaseGameLayer::update",
    "GJBaseGameLayer::getModifiedDelta",
    "GJBaseGameLayer::processCommands",
    "GJBaseGameLayer::processMoveActionsStep",
    "GJBaseGameLayer::processAreaActions",
    "GJBaseGameLayer::processAreaEffects",
    "GJEffectManager::prepareMoveActions",
    "GJEffectManager::postMoveActions",
    "GJBaseGameLayer::checkCollisions",
    "PlayerObject::update",
    "PlayerObject::updateMove",
    "PlayerObject::updateJump",
    "GJBaseGameLayer::processDynamicObjectActions",
    "GJBaseGameLayer::processTransformActions",
    "GJBaseGameLayer::processRotationActions",
    "GJBaseGameLayer::processMoveActions",
    "GJBaseGameLayer::processPlayerFollowActions",
    "GJBaseGameLayer::processAdvancedFollowActions",
    "GJBaseGameLayer::processFollowActions",
    "GJBaseGameLayer::moveObjectsSilent",
    "GJBaseGameLayer::rotateObject",
    "GJBaseGameLayer::processAreaFadeGroupAction",
    "GJBaseGameLayer::processAreaTintGroupAction",
    "GJBaseGameLayer::processAreaRotateGroupAction",
    "GJBaseGameLayer::processAreaTransformGroupAction",
    "GJBaseGameLayer::transformAreaObjects",
    "GJBaseGameLayer::getEnterEasingValue",
    "GameToolbox::multipliedColorValue [RGB]",
    "GameToolbox::transformColor [HSV]",
    "GameObject::getObjectRect",
    "GameObject::updateOrientedBox"
};

struct Counters {
    std::atomic<std::uint64_t> calls{0};
    std::atomic<std::uint64_t> inclusiveNs{0};
    std::atomic<std::uint64_t> exclusiveNs{0};
    std::atomic<std::uint64_t> maxNs{0};
};

std::array<Counters, static_cast<std::size_t>(Stage::Count)> g_counters;
thread_local bool g_profileActive = false;

struct Scope {
    Stage stage;
    Scope* parent;
    std::uint64_t startNs;
    std::uint64_t childNs = 0;

    static std::uint64_t nowNs() {
        return static_cast<std::uint64_t>(
            std::chrono::duration_cast<std::chrono::nanoseconds>(
                std::chrono::steady_clock::now().time_since_epoch()
            ).count()
        );
    }

    static thread_local Scope* current;

    explicit Scope(Stage value)
      : stage(value), parent(current), startNs(nowNs()) {
        current = this;
    }

    ~Scope() {
        const auto elapsed = nowNs() - startNs;
        current = parent;
        if (parent) parent->childNs += elapsed;

        auto& counter = g_counters[static_cast<std::size_t>(stage)];
        counter.calls.fetch_add(1, std::memory_order_relaxed);
        counter.inclusiveNs.fetch_add(elapsed, std::memory_order_relaxed);
        counter.exclusiveNs.fetch_add(
            elapsed > childNs ? elapsed - childNs : 0,
            std::memory_order_relaxed
        );

        auto previous = counter.maxNs.load(std::memory_order_relaxed);
        while (previous < elapsed &&
               !counter.maxNs.compare_exchange_weak(
                   previous, elapsed, std::memory_order_relaxed
               )) {}
    }
};

thread_local Scope* Scope::current = nullptr;

void reportWindow() {
    log::info("[PhysicsProfiler] ---- 3s CPU timing window (nanoseconds measured on game thread) ----");
    for (std::size_t i = 0; i < g_counters.size(); ++i) {
        auto& c = g_counters[i];
        const auto calls = c.calls.exchange(0, std::memory_order_relaxed);
        const auto inclusive = c.inclusiveNs.exchange(0, std::memory_order_relaxed);
        const auto exclusive = c.exclusiveNs.exchange(0, std::memory_order_relaxed);
        const auto maximum = c.maxNs.exchange(0, std::memory_order_relaxed);
        if (calls == 0) continue;

        const double avgInclusiveUs =
            static_cast<double>(inclusive) / static_cast<double>(calls) / 1000.0;
        const double avgExclusiveUs =
            static_cast<double>(exclusive) / static_cast<double>(calls) / 1000.0;
        log::info(
            "[PhysicsProfiler] {} calls={} total={:.3f}ms avg={:.2f}us exclusive_avg={:.2f}us max={:.2f}us",
            kNames[i], calls, static_cast<double>(inclusive) / 1'000'000.0,
            avgInclusiveUs, avgExclusiveUs, static_cast<double>(maximum) / 1000.0
        );
    }
}

void maybeReport() {
    static auto lastReport = std::chrono::steady_clock::now();
    const auto now = std::chrono::steady_clock::now();
    if (now - lastReport >= std::chrono::seconds(3)) {
        lastReport = now;
        reportWindow();
    }
}

} // namespace

class $modify(PhysicsProfilerBase, GJBaseGameLayer) {
    void update(float dt) {
        auto* playLayer = PlayLayer::get();
        if (!playLayer || static_cast<GJBaseGameLayer*>(playLayer) != this) {
            return GJBaseGameLayer::update(dt);
        }

        const bool wasActive = g_profileActive;
        g_profileActive = true;
        {
            Scope scope(Stage::LayerUpdate);
            GJBaseGameLayer::update(dt);
        }
        g_profileActive = wasActive;
        if (!wasActive) maybeReport();
    }

    double getModifiedDelta(float dt) {
        if (!g_profileActive) return GJBaseGameLayer::getModifiedDelta(dt);
        Scope scope(Stage::ModifiedDelta);
        return GJBaseGameLayer::getModifiedDelta(dt);
    }

    void processCommands(float dt, bool isHalfTick, bool isLastTick) {
        if (!g_profileActive) return GJBaseGameLayer::processCommands(dt, isHalfTick, isLastTick);
        Scope scope(Stage::ProcessCommands);
        GJBaseGameLayer::processCommands(dt, isHalfTick, isLastTick);
    }

    void processMoveActionsStep(float dt, bool visibleFrame) {
        if (!g_profileActive) return GJBaseGameLayer::processMoveActionsStep(dt, visibleFrame);
        Scope scope(Stage::MoveActionsStep);
        GJBaseGameLayer::processMoveActionsStep(dt, visibleFrame);
    }

    void processAreaActions(float dt, bool visibleFrame) {
        if (!g_profileActive) return GJBaseGameLayer::processAreaActions(dt, visibleFrame);
        Scope scope(Stage::AreaActions);
        GJBaseGameLayer::processAreaActions(dt, visibleFrame);
    }

    void processDynamicObjectActions(int groupID, float dt) {
        if (!g_profileActive) return GJBaseGameLayer::processDynamicObjectActions(groupID, dt);
        Scope scope(Stage::DynamicObjectActions);
        GJBaseGameLayer::processDynamicObjectActions(groupID, dt);
    }

    void processTransformActions(bool visibleFrame) {
        if (!g_profileActive) return GJBaseGameLayer::processTransformActions(visibleFrame);
        Scope scope(Stage::TransformActions);
        GJBaseGameLayer::processTransformActions(visibleFrame);
    }

    void processRotationActions() {
        if (!g_profileActive) return GJBaseGameLayer::processRotationActions();
        Scope scope(Stage::RotationActions);
        GJBaseGameLayer::processRotationActions();
    }

    void processMoveActions() {
        if (!g_profileActive) return GJBaseGameLayer::processMoveActions();
        Scope scope(Stage::MoveActions);
        GJBaseGameLayer::processMoveActions();
    }

    void processPlayerFollowActions(float dt) {
        if (!g_profileActive) return GJBaseGameLayer::processPlayerFollowActions(dt);
        Scope scope(Stage::PlayerFollowActions);
        GJBaseGameLayer::processPlayerFollowActions(dt);
    }

    void processAdvancedFollowActions(float dt) {
        if (!g_profileActive) return GJBaseGameLayer::processAdvancedFollowActions(dt);
        Scope scope(Stage::AdvancedFollowActions);
        GJBaseGameLayer::processAdvancedFollowActions(dt);
    }

    void processFollowActions() {
        if (!g_profileActive) return GJBaseGameLayer::processFollowActions();
        Scope scope(Stage::FollowActions);
        GJBaseGameLayer::processFollowActions();
    }

    void moveObjectsSilent(int groupID, double x, double y) {
        if (!g_profileActive) return GJBaseGameLayer::moveObjectsSilent(groupID, x, y);
        Scope scope(Stage::MoveObjectsSilent);
        GJBaseGameLayer::moveObjectsSilent(groupID, x, y);
    }

    void rotateObject(GameObject* object, float angle) {
        if (!g_profileActive) return GJBaseGameLayer::rotateObject(object, angle);
        Scope scope(Stage::RotateObject);
        GJBaseGameLayer::rotateObject(object, angle);
    }

    void processAreaFadeGroupAction(
        cocos2d::CCArray* objects, EnterEffectInstance* effect, cocos2d::CCPoint center, bool visibleFrame
    ) {
        if (!g_profileActive) return GJBaseGameLayer::processAreaFadeGroupAction(objects, effect, center, visibleFrame);
        Scope scope(Stage::AreaFadeGroupAction);
        GJBaseGameLayer::processAreaFadeGroupAction(objects, effect, center, visibleFrame);
    }

    void processAreaTintGroupAction(
        cocos2d::CCArray* objects, EnterEffectInstance* effect, cocos2d::CCPoint center, bool visibleFrame
    ) {
        if (!g_profileActive) return GJBaseGameLayer::processAreaTintGroupAction(objects, effect, center, visibleFrame);
        Scope scope(Stage::AreaTintGroupAction);
        GJBaseGameLayer::processAreaTintGroupAction(objects, effect, center, visibleFrame);
    }

    void processAreaRotateGroupAction(
        cocos2d::CCArray* objects, EnterEffectInstance* effect, cocos2d::CCPoint center,
        int a, int b, int c, int d, int e, bool f, bool g
    ) {
        if (!g_profileActive) return GJBaseGameLayer::processAreaRotateGroupAction(objects, effect, center, a, b, c, d, e, f, g);
        Scope scope(Stage::AreaRotateGroupAction);
        GJBaseGameLayer::processAreaRotateGroupAction(objects, effect, center, a, b, c, d, e, f, g);
    }

    void processAreaTransformGroupAction(
        cocos2d::CCArray* objects, EnterEffectInstance* effect, cocos2d::CCPoint center,
        int a, int b, int c, int d, int e, bool f, bool g
    ) {
        if (!g_profileActive) return GJBaseGameLayer::processAreaTransformGroupAction(objects, effect, center, a, b, c, d, e, f, g);
        Scope scope(Stage::AreaTransformGroupAction);
        GJBaseGameLayer::processAreaTransformGroupAction(objects, effect, center, a, b, c, d, e, f, g);
    }

    void transformAreaObjects(
        GameObject* object, cocos2d::CCArray* objects,
        float scaleX, float scaleY, bool reset
    ) {
        if (!g_profileActive) {
            return GJBaseGameLayer::transformAreaObjects(object, objects, scaleX, scaleY, reset);
        }
        Scope scope(Stage::TransformAreaObjects);
        GJBaseGameLayer::transformAreaObjects(object, objects, scaleX, scaleY, reset);
    }

    float getEnterEasingValue(float value, int easingType, float easingRate, int easingBuffer) {
        if (!g_profileActive) {
            return GJBaseGameLayer::getEnterEasingValue(value, easingType, easingRate, easingBuffer);
        }
        Scope scope(Stage::EnterEasingValue);
        return GJBaseGameLayer::getEnterEasingValue(value, easingType, easingRate, easingBuffer);
    }

    void processAreaEffects(
        gd::vector<EnterEffectInstance>* effects,
        GJAreaActionType type,
        float dt,
        bool visibleFrame
    ) {
        if (!g_profileActive) {
            return GJBaseGameLayer::processAreaEffects(effects, type, dt, visibleFrame);
        }
        Scope scope(Stage::AreaEffects);
        GJBaseGameLayer::processAreaEffects(effects, type, dt, visibleFrame);
    }

    int checkCollisions(PlayerObject* object, float dt, bool ignoreDamage) {
        if (!g_profileActive) return GJBaseGameLayer::checkCollisions(object, dt, ignoreDamage);
        Scope scope(Stage::CheckCollisions);
        return GJBaseGameLayer::checkCollisions(object, dt, ignoreDamage);
    }
};

class $modify(PhysicsProfilerEffects, GJEffectManager) {
    void prepareMoveActions(float dt, bool intermediate) {
        if (!g_profileActive) return GJEffectManager::prepareMoveActions(dt, intermediate);
        Scope scope(Stage::PrepareMoveActions);
        GJEffectManager::prepareMoveActions(dt, intermediate);
    }

    void postMoveActions() {
        if (!g_profileActive) return GJEffectManager::postMoveActions();
        Scope scope(Stage::PostMoveActions);
        GJEffectManager::postMoveActions();
    }
};

class $modify(PhysicsProfilerPlayer, PlayerObject) {
    void update(float dt) {
        if (!g_profileActive) return PlayerObject::update(dt);
        Scope scope(Stage::PlayerUpdate);
        PlayerObject::update(dt);
    }

    void updateMove(float dt) {
        if (!g_profileActive) return PlayerObject::updateMove(dt);
        Scope scope(Stage::PlayerUpdateMove);
        PlayerObject::updateMove(dt);
    }

    void updateJump(float dt) {
        if (!g_profileActive) return PlayerObject::updateJump(dt);
        Scope scope(Stage::PlayerUpdateJump);
        PlayerObject::updateJump(dt);
    }
};

class $modify(PhysicsProfilerObjects, GameObject) {
    cocos2d::CCRect const& getObjectRect() {
        if (!g_profileActive) return GameObject::getObjectRect();
        Scope scope(Stage::ObjectRect);
        return GameObject::getObjectRect();
    }

    void updateOrientedBox() {
        if (!g_profileActive) return GameObject::updateOrientedBox();
        Scope scope(Stage::OrientedBoxUpdate);
        GameObject::updateOrientedBox();
    }
};

class $modify(PhysicsProfilerToolbox, GameToolbox) {
    static cocos2d::ccColor3B multipliedColorValue(
        cocos2d::ccColor3B minColor,
        cocos2d::ccColor3B maxColor,
        float factor
    ) {
        if (!g_profileActive) {
            return GameToolbox::multipliedColorValue(minColor, maxColor, factor);
        }
        Scope scope(Stage::RGBColorBlend);
        return GameToolbox::multipliedColorValue(minColor, maxColor, factor);
    }

    static cocos2d::ccColor3B transformColor(
        cocos2d::ccColor3B const& color,
        cocos2d::ccHSVValue hsv
    ) {
        if (!g_profileActive) {
            return GameToolbox::transformColor(color, hsv);
        }
        Scope scope(Stage::HSVColorTransform);
        return GameToolbox::transformColor(color, hsv);
    }
};

$on_mod(Loaded) {
    log::info("[PhysicsProfiler] Loaded for GD 2.2081. Measurement only; TPS and physics are unchanged.");
}
