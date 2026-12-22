#include "Gd22AxmolRuntime.h"

#include "axmol/2d/Action.h"
#include "axmol/2d/Sprite.h"
#include "axmol/2d/SpriteFrame.h"
#include "axmol/math/Color.h"

#include <cmath>
#include <new>
#include <utility>

namespace falkana::engine {

Gd22AxmolRuntime* Gd22AxmolRuntime::create() {
    auto* runtime = new (std::nothrow) Gd22AxmolRuntime();
    if (!runtime)
        return nullptr;
    if (!runtime->init()) {
        runtime->release();
        return nullptr;
    }
    runtime->autorelease();
    return runtime;
}

bool Gd22AxmolRuntime::init() {
    if (!ax::Node::init())
        return false;
    scheduleUpdate();
    return true;
}

void Gd22AxmolRuntime::update(float renderDelta) {
    _lastUpdateValid = false;
    if (!std::isfinite(renderDelta) || renderDelta < 0.0f)
        return;

    // Do not report a successful simulation frame when the RobTop/gameplay
    // phase callbacks have not been connected yet. Rendering may continue,
    // but frameIndex and lastUpdateValid remain unchanged until a real phase
    // implementation is installed by the game adapter.
    if (!hasSimulationCallbacks())
        return;

    const double modifiedDelta = _deltaProvider
        ? _deltaProvider(static_cast<double>(renderDelta))
        : static_cast<double>(renderDelta);
    const double timewarp = _timewarpProvider ? _timewarpProvider() : 1.0;

    try {
        _lastPlan = core::Gd22StepPlan::make(modifiedDelta, timewarp);
        const auto readTimewarp = [this]() {
            return _timewarpProvider ? _timewarpProvider() : 1.0;
        };
        core::Gd22SimulationPipeline::runCompleteAdaptive(
            modifiedDelta, timewarp, readTimewarp, _callbacks);
        ++_frameIndex;
        _lastUpdateValid = true;
    } catch (...) {
        // Invalid timing input must not unwind through Axmol's render loop.
        // The host can inspect lastUpdateValid() and recover/reset game state.
        _lastUpdateValid = false;
    }
}

const compat::CocosPointAbi* Gd22AxmolRuntime::bridgeOriginalGetPosition(
    const void* original, compat::OriginalGetPosition originalFallback) const {
    return compat::dispatchCocosGetPosition(
        this, original,
        +[](const void* context, const void* receiver) -> ax::Node* {
            const auto* runtime = static_cast<const Gd22AxmolRuntime*>(context);
            return runtime ? runtime->resolveOriginalNode(receiver) : nullptr;
        },
        originalFallback);
}

void Gd22AxmolRuntime::setPhaseCallback(
    core::Gd22Phase phase,
    core::Gd22SimulationPipeline::Callback callback) {
    const auto index = static_cast<std::size_t>(phase);
    if (index >= _callbacks.size())
        return;
    _callbacks[index] = std::move(callback);
}

void Gd22AxmolRuntime::clearPhaseCallbacks() {
    for (auto& callback : _callbacks)
        callback = {};
}

ax::Node* Gd22AxmolRuntime::resolveOriginalNode(const void* original) const {
    const auto handle = _nodeBindings.findOriginal(original);
    if (!handle)
        return nullptr;
    return static_cast<ax::Node*>(_nodeBindings.resolve(*handle));
}

bool Gd22AxmolRuntime::runActionForOriginalNode(const void* original, ax::Action* action) {
    auto* node = resolveOriginalNode(original);
    return node && action && node->runAction(action) != nullptr;
}

bool Gd22AxmolRuntime::stopActionByTagForOriginalNode(const void* original, int tag) {
    auto* node = resolveOriginalNode(original);
    if (!node || !node->getActionByTag(tag))
        return false;
    node->stopActionByTag(tag);
    return true;
}

bool Gd22AxmolRuntime::stopAllActionsForOriginalNode(const void* original) {
    auto* node = resolveOriginalNode(original);
    if (!node)
        return false;
    node->stopAllActions();
    return true;
}

std::size_t Gd22AxmolRuntime::originalNodeRunningActionCount(const void* original) const {
    auto* node = resolveOriginalNode(original);
    return node ? static_cast<std::size_t>(node->getNumberOfRunningActions()) : 0U;
}

bool Gd22AxmolRuntime::setSpriteFrameForOriginalNode(
    const void* original, ax::SpriteFrame* frame) {
    auto* sprite = dynamic_cast<ax::Sprite*>(resolveOriginalNode(original));
    if (!sprite || !frame)
        return false;
    sprite->setSpriteFrame(frame);
    return sprite->isFrameDisplayed(frame);
}

bool Gd22AxmolRuntime::setSpriteTextureForOriginalNode(
    const void* original, ax::Texture2D* texture) {
    auto* sprite = dynamic_cast<ax::Sprite*>(resolveOriginalNode(original));
    if (!sprite || !texture)
        return false;
    sprite->setTexture(texture);
    return sprite->getTexture() == texture;
}

bool Gd22AxmolRuntime::setPositionForOriginalNode(
    const void* original, const ax::Vec2& position) {
    auto* node = resolveOriginalNode(original);
    if (!node)
        return false;
    node->setPosition(position);
    return node->getPosition() == position;
}

bool Gd22AxmolRuntime::setRotationForOriginalNode(const void* original, float degrees) {
    auto* node = resolveOriginalNode(original);
    if (!node || !std::isfinite(degrees))
        return false;
    node->setRotation(degrees);
    return node->getRotation() == degrees;
}

bool Gd22AxmolRuntime::setScaleForOriginalNode(const void* original, float scale) {
    auto* node = resolveOriginalNode(original);
    if (!node || !std::isfinite(scale))
        return false;
    node->setScale(scale);
    return node->getScaleX() == scale && node->getScaleY() == scale;
}

bool Gd22AxmolRuntime::setScaleXYForOriginalNode(
    const void* original, float scaleX, float scaleY) {
    auto* node = resolveOriginalNode(original);
    if (!node || !std::isfinite(scaleX) || !std::isfinite(scaleY))
        return false;
    node->setScale(scaleX, scaleY);
    return node->getScaleX() == scaleX && node->getScaleY() == scaleY;
}

bool Gd22AxmolRuntime::setVisibleForOriginalNode(const void* original, bool visible) {
    auto* node = resolveOriginalNode(original);
    if (!node)
        return false;
    node->setVisible(visible);
    return node->isVisible() == visible;
}

bool Gd22AxmolRuntime::setOpacityForOriginalNode(
    const void* original, std::uint8_t opacity) {
    auto* node = resolveOriginalNode(original);
    if (!node)
        return false;
    node->setOpacity(opacity);
    return node->getOpacity() == opacity;
}

bool Gd22AxmolRuntime::setColorForOriginalNode(
    const void* original, const ax::Color32& color) {
    auto* node = resolveOriginalNode(original);
    if (!node)
        return false;
    node->setColor(color);
    return node->getColor() == color;
}

bool Gd22AxmolRuntime::scheduleUpdateForOriginalNode(const void* original, int priority) {
    auto* node = resolveOriginalNode(original);
    if (!node)
        return false;
    node->scheduleUpdateWithPriority(priority);
    return true;
}

bool Gd22AxmolRuntime::unscheduleUpdateForOriginalNode(const void* original) {
    auto* node = resolveOriginalNode(original);
    if (!node)
        return false;
    node->unscheduleUpdate();
    return true;
}

bool Gd22AxmolRuntime::scheduleCallbackForOriginalNode(
    const void* original, std::function<void(float)> callback, float interval,
    unsigned int repeat, float delay, std::string_view key) {
    auto* node = resolveOriginalNode(original);
    if (!node || !callback || key.empty() || !std::isfinite(interval) ||
        interval < 0.0f || !std::isfinite(delay) || delay < 0.0f)
        return false;
    node->schedule(callback, interval, repeat, delay, key);
    return true;
}

bool Gd22AxmolRuntime::scheduleOnceForOriginalNode(
    const void* original, std::function<void(float)> callback,
    float delay, std::string_view key) {
    auto* node = resolveOriginalNode(original);
    if (!node || !callback || key.empty() || !std::isfinite(delay) || delay < 0.0f)
        return false;
    node->scheduleOnce(callback, delay, key);
    return true;
}

bool Gd22AxmolRuntime::unscheduleCallbackForOriginalNode(
    const void* original, std::string_view key) {
    auto* node = resolveOriginalNode(original);
    if (!node || key.empty())
        return false;
    node->unschedule(key);
    return true;
}

bool Gd22AxmolRuntime::unscheduleAllCallbacksForOriginalNode(const void* original) {
    auto* node = resolveOriginalNode(original);
    if (!node)
        return false;
    node->unscheduleAllCallbacks();
    return true;
}

bool Gd22AxmolRuntime::pauseOriginalNode(const void* original) {
    auto* node = resolveOriginalNode(original);
    if (!node)
        return false;
    node->pause();
    return true;
}

bool Gd22AxmolRuntime::resumeOriginalNode(const void* original) {
    auto* node = resolveOriginalNode(original);
    if (!node)
        return false;
    node->resume();
    return true;
}

bool Gd22AxmolRuntime::hasSimulationCallbacks() const noexcept {
    // A partially populated phase table is not a valid game simulation:
    // silently skipping any phase can change RobTop's update ordering.
    // Require the complete 15-phase adapter before advancing simulation time.
    for (const auto& callback : _callbacks) {
        if (!callback)
            return false;
    }
    return true;
}

} // namespace falkana::engine
