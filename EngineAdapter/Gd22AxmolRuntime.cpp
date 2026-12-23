#include "Gd22AxmolRuntime.h"
#include "Gd22081OriginalGameplayBridge.h"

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

    // Prefer the exact 2.2081 native GJBaseGameLayer::update entrypoint when
    // an original layer has been registered by the host. This executes the
    // complete original per-step order (input, spawn/effects, player update,
    // collision, triggers, camera and snapshots) once per render update.
    // The bridge validates the original ELF build-id before resolving the
    // function address and never casts an Axmol node to a RobTop object.
    auto& nativeGameplay = Gd22081OriginalGameplayBridge::instance();
    if (nativeGameplay.isBound()) {
        _lastUpdateValid = nativeGameplay.update(renderDelta);
        if (_lastUpdateValid)
            ++_frameIndex;
        return;
    }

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

bool Gd22AxmolRuntime::installGameplayAdapters(
    gameplay::Gd22GameplayAdapterBundle::Providers providers) {
    if (!providers.currentTimewarp)
        return false;
    auto callbacks = _callbacks;
    auto readTimewarp = providers.currentTimewarp;
    if (!_gameplayAdapters.bind(callbacks, std::move(providers)))
        return false;
    _callbacks = std::move(callbacks);
    _timewarpProvider = std::move(readTimewarp);
    return true;
}



bool Gd22AxmolRuntime::removeShadowNodeForOriginal(
    const void* original, bool cleanup) {
    ax::Node* node = resolveOriginalNode(original);
    if (!node)
        return false;
    ax::Node* parent = node->getParent();
    if (!parent)
        return false;

    if (parent == this) {
        if (cleanup) {
            if (!_pointerCompat.removeForSubtree(*node) ||
                !_nodeTree.unbindSubtreeMappings(*node))
                return false;
        }
        removeChild(node, cleanup);
        return true;
    }

    const auto parentBinding = _nodeBindings.findAxmol(parent);
    if (!parentBinding)
        return false;
    return detachOriginalNode(parentBinding->original, original,
                              *parent, *node, cleanup);
}

bool Gd22AxmolRuntime::createShadowNodeForOriginal(
    const void* original, const void* originalParent,
    const std::function<ax::Node*()>& factory,
    int localZOrder, int tag) {
    if (!original || !factory || _nodeBindings.findOriginal(original))
        return false;

    // The factory is responsible for selecting Node/Sprite/particle/etc.
    // according to the decoded original Cocos runtime class and asset mapping.
    ax::Node* shadow = factory();
    if (!shadow || shadow->getParent())
        return false;

    if (!bindOriginalNode(original, *shadow,
            compat::CocosNodeBindingRegistry::Ownership::AdapterOwned))
        return false;

    bool attached = false;
    if (originalParent) {
        ax::Node* parent = resolveOriginalNode(originalParent);
        attached = parent && attachOriginalNode(
            originalParent, original, *parent, *shadow, localZOrder, tag);
    } else {
        // A null original parent denotes a scene/root node owned by this
        // runtime. addChild retains the factory's autoreleased node.
        addChild(shadow, localZOrder, tag);
        attached = shadow->getParent() == this;
    }

    if (!attached) {
        _nodeBindings.unbindOriginal(original);
        return false;
    }
    return true;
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

bool Gd22AxmolRuntime::setSpriteTextureRectForOriginalNode(
    const void* original, const ax::Rect& rect) {
    auto* sprite = dynamic_cast<ax::Sprite*>(resolveOriginalNode(original));
    if (!sprite || !std::isfinite(rect.origin.x) || !std::isfinite(rect.origin.y) ||
        !std::isfinite(rect.size.width) || !std::isfinite(rect.size.height) ||
        rect.size.width < 0.0f || rect.size.height < 0.0f)
        return false;
    sprite->setTextureRect(rect);
    const auto& actual = sprite->getTextureRect();
    return actual.origin.x == rect.origin.x && actual.origin.y == rect.origin.y &&
           actual.size.width == rect.size.width && actual.size.height == rect.size.height;
}

bool Gd22AxmolRuntime::setSpriteTextureRectForOriginalNode(
    const void* original, const ax::Rect& rect, bool rotated,
    const ax::Vec2& untrimmedSize) {
    auto* sprite = dynamic_cast<ax::Sprite*>(resolveOriginalNode(original));
    if (!sprite || !std::isfinite(rect.origin.x) || !std::isfinite(rect.origin.y) ||
        !std::isfinite(rect.size.width) || !std::isfinite(rect.size.height) ||
        !std::isfinite(untrimmedSize.x) || !std::isfinite(untrimmedSize.y) ||
        rect.size.width < 0.0f || rect.size.height < 0.0f ||
        untrimmedSize.x < 0.0f || untrimmedSize.y < 0.0f)
        return false;
    sprite->setTextureRect(rect, rotated, untrimmedSize);
    const auto& actual = sprite->getTextureRect();
    return actual.origin.x == rect.origin.x && actual.origin.y == rect.origin.y &&
           actual.size.width == rect.size.width && actual.size.height == rect.size.height;
}

bool Gd22AxmolRuntime::setSpriteFlipXForOriginalNode(
    const void* original, bool flipped) {
    auto* sprite = dynamic_cast<ax::Sprite*>(resolveOriginalNode(original));
    if (!sprite) return false;
    sprite->setFlippedX(flipped);
    return sprite->isFlippedX() == flipped;
}

bool Gd22AxmolRuntime::setSpriteFlipYForOriginalNode(
    const void* original, bool flipped) {
    auto* sprite = dynamic_cast<ax::Sprite*>(resolveOriginalNode(original));
    if (!sprite) return false;
    sprite->setFlippedY(flipped);
    return sprite->isFlippedY() == flipped;
}

bool Gd22AxmolRuntime::spriteFlipXForOriginalNode(
    const void* original, bool& flipped) const {
    const auto* sprite = dynamic_cast<const ax::Sprite*>(resolveOriginalNode(original));
    if (!sprite) return false;
    flipped = sprite->isFlippedX();
    return true;
}

bool Gd22AxmolRuntime::spriteFlipYForOriginalNode(
    const void* original, bool& flipped) const {
    const auto* sprite = dynamic_cast<const ax::Sprite*>(resolveOriginalNode(original));
    if (!sprite) return false;
    flipped = sprite->isFlippedY();
    return true;
}

bool Gd22AxmolRuntime::spriteTextureRectForOriginalNode(
    const void* original, ax::Rect& rect) const {
    const auto* sprite = dynamic_cast<const ax::Sprite*>(resolveOriginalNode(original));
    if (!sprite) return false;
    rect = sprite->getTextureRect();
    return true;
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


bool Gd22AxmolRuntime::setAnchorPointForOriginalNode(
    const void* original, const ax::Vec2& anchor) {
    auto* node = resolveOriginalNode(original);
    if (!node || !std::isfinite(anchor.x) || !std::isfinite(anchor.y))
        return false;
    node->setAnchorPoint(anchor);
    return true;
}

bool Gd22AxmolRuntime::setContentSizeForOriginalNode(
    const void* original, const ax::Vec2& size) {
    auto* node = resolveOriginalNode(original);
    if (!node || !std::isfinite(size.x) || !std::isfinite(size.y) ||
        size.x < 0.0f || size.y < 0.0f)
        return false;
    node->setContentSize(size);
    return true;
}

bool Gd22AxmolRuntime::setPosition3DForOriginalNode(
    const void* original, const ax::Vec3& position) {
    auto* node = resolveOriginalNode(original);
    if (!node || !std::isfinite(position.x) || !std::isfinite(position.y) ||
        !std::isfinite(position.z))
        return false;
    node->setPosition3D(position);
    return true;
}

bool Gd22AxmolRuntime::setPositionXForOriginalNode(const void* original, float x) {
    auto* node = resolveOriginalNode(original);
    if (!node || !std::isfinite(x))
        return false;
    node->setPositionX(x);
    return true;
}

bool Gd22AxmolRuntime::setPositionYForOriginalNode(const void* original, float y) {
    auto* node = resolveOriginalNode(original);
    if (!node || !std::isfinite(y))
        return false;
    node->setPositionY(y);
    return true;
}

bool Gd22AxmolRuntime::setPositionZForOriginalNode(const void* original, float z) {
    auto* node = resolveOriginalNode(original);
    if (!node || !std::isfinite(z))
        return false;
    node->setPositionZ(z);
    return true;
}

bool Gd22AxmolRuntime::setRotationSkewForOriginalNode(
    const void* original, float x, float y) {
    auto* node = resolveOriginalNode(original);
    if (!node || !std::isfinite(x) || !std::isfinite(y))
        return false;
    node->setRotationSkewX(x);
    node->setRotationSkewY(y);
    return true;
}

bool Gd22AxmolRuntime::setSkewForOriginalNode(
    const void* original, float x, float y) {
    auto* node = resolveOriginalNode(original);
    if (!node || !std::isfinite(x) || !std::isfinite(y))
        return false;
    node->setSkewX(x);
    node->setSkewY(y);
    return true;
}

bool Gd22AxmolRuntime::setLocalZOrderForOriginalNode(const void* original, int zOrder) {
    auto* node = resolveOriginalNode(original);
    if (!node)
        return false;
    node->setLocalZOrder(zOrder);
    return true;
}

bool Gd22AxmolRuntime::setTagForOriginalNode(const void* original, int tag) {
    auto* node = resolveOriginalNode(original);
    if (!node)
        return false;
    node->setTag(tag);
    return true;
}

bool Gd22AxmolRuntime::setNameForOriginalNode(
    const void* original, std::string_view name) {
    auto* node = resolveOriginalNode(original);
    if (!node)
        return false;
    node->setName(name);
    return true;
}

bool Gd22AxmolRuntime::setCameraMaskForOriginalNode(
    const void* original, unsigned short mask, bool applyChildren) {
    auto* node = resolveOriginalNode(original);
    if (!node)
        return false;
    node->setCameraMask(mask, applyChildren);
    return true;
}

bool Gd22AxmolRuntime::setCascadeColorEnabledForOriginalNode(
    const void* original, bool enabled) {
    auto* node = resolveOriginalNode(original);
    if (!node)
        return false;
    node->setCascadeColorEnabled(enabled);
    return true;
}

bool Gd22AxmolRuntime::setCascadeOpacityEnabledForOriginalNode(
    const void* original, bool enabled) {
    auto* node = resolveOriginalNode(original);
    if (!node)
        return false;
    node->setCascadeOpacityEnabled(enabled);
    return true;
}

bool Gd22AxmolRuntime::setOpacityModifyRGBForOriginalNode(
    const void* original, bool enabled) {
    auto* node = resolveOriginalNode(original);
    if (!node)
        return false;
    node->setOpacityModifyRGB(enabled);
    return true;
}

bool Gd22AxmolRuntime::setIgnoreAnchorPointForPosition(
    const void* original, bool ignore) {
    auto* node = resolveOriginalNode(original);
    if (!node)
        return false;
    node->setIgnoreAnchorPointForPosition(ignore);
    return true;
}


bool Gd22AxmolRuntime::synchronizeOriginalNodeState(
    const void* original, const compat::CocosNodeState& state) {
    auto* node = resolveOriginalNode(original);
    if (!node ||
        !std::isfinite(state.position.x) || !std::isfinite(state.position.y) ||
        !std::isfinite(state.anchorPoint.x) || !std::isfinite(state.anchorPoint.y) ||
        !std::isfinite(state.contentSize.x) || !std::isfinite(state.contentSize.y) ||
        state.contentSize.x < 0.0f || state.contentSize.y < 0.0f ||
        !std::isfinite(state.rotation) ||
        !std::isfinite(state.scaleX) || !std::isfinite(state.scaleY) ||
        !std::isfinite(state.skewX) || !std::isfinite(state.skewY))
        return false;

    // Validate the complete snapshot before mutating the shadow node. This
    // keeps malformed source data from leaving a half-updated Axmol object.
    node->setPosition(state.position);
    node->setAnchorPoint(state.anchorPoint);
    node->setContentSize(state.contentSize);
    node->setRotation(state.rotation);
    node->setScale(state.scaleX, state.scaleY);
    node->setSkewX(state.skewX);
    node->setSkewY(state.skewY);
    node->setLocalZOrder(state.localZOrder);
    node->setTag(state.tag);
    node->setColor(state.color);
    node->setOpacity(state.opacity);
    node->setVisible(state.visible);
    node->setCascadeColorEnabled(state.cascadeColor);
    node->setCascadeOpacityEnabled(state.cascadeOpacity);
    node->setIgnoreAnchorPointForPosition(state.ignoreAnchorPointForPosition);
    return true;
}

bool Gd22AxmolRuntime::snapshotShadowNodeStateForOriginal(
    const void* original, compat::CocosNodeState& destination) const {
    const auto* node = resolveOriginalNode(original);
    if (!node)
        return false;

    compat::CocosNodeState snapshot;
    snapshot.position = node->getPosition();
    snapshot.anchorPoint = node->getAnchorPoint();
    snapshot.contentSize = node->getContentSize();
    snapshot.color = node->getColor();
    snapshot.rotation = node->getRotation();
    snapshot.scaleX = node->getScaleX();
    snapshot.scaleY = node->getScaleY();
    snapshot.skewX = node->getSkewX();
    snapshot.skewY = node->getSkewY();
    snapshot.localZOrder = node->getLocalZOrder();
    snapshot.tag = node->getTag();
    snapshot.opacity = node->getOpacity();
    snapshot.visible = node->isVisible();
    snapshot.cascadeColor = node->isCascadeColorEnabled();
    snapshot.cascadeOpacity = node->isCascadeOpacityEnabled();
    snapshot.ignoreAnchorPointForPosition = node->isIgnoreAnchorPointForPosition();

    // Publish only after a complete snapshot has been assembled and checked.
    if (!std::isfinite(snapshot.position.x) || !std::isfinite(snapshot.position.y) ||
        !std::isfinite(snapshot.anchorPoint.x) || !std::isfinite(snapshot.anchorPoint.y) ||
        !std::isfinite(snapshot.contentSize.x) || !std::isfinite(snapshot.contentSize.y) ||
        snapshot.contentSize.x < 0.0f || snapshot.contentSize.y < 0.0f ||
        !std::isfinite(snapshot.rotation) || !std::isfinite(snapshot.scaleX) ||
        !std::isfinite(snapshot.scaleY) || !std::isfinite(snapshot.skewX) ||
        !std::isfinite(snapshot.skewY))
        return false;
    destination = snapshot;
    return true;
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
