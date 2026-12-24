#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <utility>
#include <string_view>
#include <vector>

#include "axmol/scene/Node.h"
#include "CocosNodeArrayCompat.h"
#include "CocosNodeStateCompat.h"
#include "CocosNodeReverseCompat.h"
#include "Gd22CCNodeGetPositionBridge.h"
#include "CocosNodeTreeCompat.h"
#include "Gd22SimulationPipeline.h"
#include "Gd22GameplayAdapterBundle.h"
#include "Gd22AudioCompat.h"
#include "Gd22PointerCompat.h"
#include "Gd22StepPlan.h"
#include "MotionDepthProvider.h"

namespace ax { class Action; class Sprite; class SpriteFrame; class Texture2D; struct Color32; struct Vec2; struct Vec3; }

namespace falkana::engine {

// Axmol update-loop adapter for the Geometry Dash 2.2 simulation core.
// The game-specific callbacks are deliberately injected: this class does not
// invent or replace RobTop's missing BaseGameLayer/player/object implementation.
class Gd22AxmolRuntime final : public ax::Node {
public:
    using DeltaProvider = std::function<double(double renderDelta)>;
    using TimewarpProvider = std::function<double()>;

    static Gd22AxmolRuntime* create();

    bool init() override;
    void update(float renderDelta) override;

    void setDeltaProvider(DeltaProvider provider) { _deltaProvider = std::move(provider); }
    void setTimewarpProvider(TimewarpProvider provider) { _timewarpProvider = std::move(provider); }
    void setPhaseCallbacks(core::Gd22SimulationPipeline::PhaseCallbacks callbacks) {
        _callbacks = std::move(callbacks);
    }

    void setPhaseCallback(core::Gd22Phase phase,
                          core::Gd22SimulationPipeline::Callback callback);
    void clearPhaseCallbacks();

    // Owns the adapter bundle for as long as its callbacks are installed.
    // Providers must reference verified live game objects/state.
    bool installGameplayAdapters(gameplay::Gd22GameplayAdapterBundle::Providers providers);

    // Render adapters submit post-transform NDC positions and positive
    // view-space depth. This bridge deliberately does not infer depth from
    // 2D z-order or fabricate motion for objects without a previous frame.
    void beginMotionDepthFrame(std::uint64_t renderFrameId) {
        _motionDepth.beginFrame(renderFrameId);
    }
    bool submitMotionDepthSample(std::uint64_t objectId,
                                 renderdata::Vec2 currentNdc,
                                 float positiveViewDepth) {
        return _motionDepth.submit(objectId, currentNdc, positiveViewDepth);
    }
    const renderdata::MotionDepthFrame& motionDepthFrame() const noexcept {
        return _motionDepth.frame();
    }
    void resetMotionDepthHistory() noexcept { _motionDepth.reset(); }

    // Original Cocos identity -> Axmol node lifecycle bridge. These calls do
    // not reinterpret original pointers and do not transfer ownership.
    // Create and attach an Axmol shadow for one original Cocos node.
    // factory must return an Axmol node with the normal Axmol create()/autorelease
    // contract. The original pointer is used only as an identity key.
    bool createShadowNodeForOriginal(
        const void* original, const void* originalParent,
        const std::function<ax::Node*()>& factory,
        int localZOrder = 0, int tag = 0);
    bool bindOriginalNode(const void* original, ax::Node& node,
                         compat::CocosNodeBindingRegistry::Ownership ownership) {
        return _nodeTree.registerNode(original, node, ownership);
    }
    bool attachOriginalNode(const void* originalParent, const void* originalChild,
                            ax::Node& parent, ax::Node& child,
                            int localZOrder, int tag) {
        return _nodeTree.attach(originalParent, originalChild, parent, child,
                                localZOrder, tag);
    }
    bool removeShadowNodeForOriginal(const void* original, bool cleanup = true);
    bool reorderOriginalNode(const void* originalParent, const void* originalChild,
                             ax::Node& parent, ax::Node& child, int localZOrder) {
        return _nodeTree.reorder(originalParent, originalChild, parent, child,
                                 localZOrder);
    }
    bool detachOriginalNode(const void* originalParent, const void* originalChild,
                            ax::Node& parent, ax::Node& child, bool cleanup) {
        if (cleanup && !_pointerCompat.removeForSubtree(child))
            return false;
        return _nodeTree.detach(originalParent, originalChild, parent, child, cleanup);
    }
    bool registerPointerCallbacksForOriginalNode(
        const void* original, ax::Node& node, Gd22PointerCompat::Callbacks callbacks,
        int priority = 0, bool swallowTouches = false) {
        return _pointerCompat.registerForOriginalNode(
            original, node, std::move(callbacks), priority, swallowTouches);
    }
    bool removePointerCallbacksForOriginalNode(const void* original) {
        return _pointerCompat.removeForOriginalNode(original);
    }
    std::size_t originalNodePointerListenerCount() const noexcept {
        return _pointerCompat.size();
    }
    bool synchronizeOriginalChildren(const void* originalParent, ax::Node& parent,
        const gd22081::cocos_abi::CCArrayStorageAbi& originalChildren) {
        return compat::synchronizeChildArrivalOrder(originalParent, parent,
                                                      originalChildren, _nodeBindings);
    }
    compat::CocosNodeBindingRegistry& nodeBindings() noexcept { return _nodeBindings; }

    // Reverse hierarchy queries for Cocos-facing call adapters. Returned
    // identities are valid only while their generation-checked bindings live.
    const void* originalIdentityForShadowNode(const ax::Node& node) const {
        return compat::originalIdentityForAxmolNode(node, _nodeBindings);
    }
    bool originalParentForShadowNode(const ax::Node& node,
                                     const void*& originalParent) const {
        return compat::originalParentForAxmolNode(node, _nodeBindings, originalParent);
    }
    const void* originalChildForShadowNodeByTag(const ax::Node& parent, int tag) const {
        return compat::originalChildForAxmolNodeByTag(parent, tag, _nodeBindings);
    }

    const void* originalChildForShadowNodeByName(
        const ax::Node& parent, std::string_view name) const {
        return compat::originalChildForAxmolNodeByName(parent, name, _nodeBindings);
    }
    const void* originalChildForShadowNodeAtIndex(
        const ax::Node& parent, std::size_t index) const {
        return compat::originalChildForAxmolNodeAtIndex(parent, index, _nodeBindings);
    }
    std::size_t mappedShadowChildCount(const ax::Node& parent) const {
        return compat::mappedAxmolChildCount(parent, _nodeBindings);
    }

    bool copyOriginalChildrenForShadowNode(
        const ax::Node& parent, std::vector<const void*>& destination) const {
        return compat::copyOriginalChildIdentitiesForAxmolNode(parent, _nodeBindings,
                                                                destination);
    }

    // ABI bridge for original CCNode::getPosition() reference-return calls.
    // Unmapped objects use the supplied original-function trampoline.
    const compat::CocosPointAbi* bridgeOriginalGetPosition(
        const void* original, compat::OriginalGetPosition originalFallback) const;

    // Dispatch Cocos-style action/frame operations through the mapped Axmol
    // object. The original pointer is identity-only; no Cocos pointer is cast.
    bool runActionForOriginalNode(const void* original, ax::Action* action);
    bool stopActionByTagForOriginalNode(const void* original, int tag);
    bool stopAllActionsForOriginalNode(const void* original);
    std::size_t originalNodeRunningActionCount(const void* original) const;
    bool setSpriteFrameForOriginalNode(const void* original, ax::SpriteFrame* frame);
    bool setSpriteTextureForOriginalNode(const void* original, ax::Texture2D* texture);
    bool setSpriteTextureRectForOriginalNode(const void* original, const ax::Rect& rect);
    bool setSpriteTextureRectForOriginalNode(const void* original, const ax::Rect& rect,
                                             bool rotated, const ax::Vec2& untrimmedSize);
    bool setSpriteFlipXForOriginalNode(const void* original, bool flipped);
    bool setSpriteFlipYForOriginalNode(const void* original, bool flipped);
    bool spriteFlipXForOriginalNode(const void* original, bool& flipped) const;
    bool spriteFlipYForOriginalNode(const void* original, bool& flipped) const;
    bool spriteTextureRectForOriginalNode(const void* original, ax::Rect& rect) const;
    bool setPositionForOriginalNode(const void* original, const ax::Vec2& position);
    bool setRotationForOriginalNode(const void* original, float degrees);
    bool setScaleForOriginalNode(const void* original, float scale);
    bool setScaleXYForOriginalNode(const void* original, float scaleX, float scaleY);
    bool setAnchorPointForOriginalNode(const void* original, const ax::Vec2& anchor);
    bool setContentSizeForOriginalNode(const void* original, const ax::Vec2& size);
    bool setPosition3DForOriginalNode(const void* original, const ax::Vec3& position);
    bool setPositionXForOriginalNode(const void* original, float x);
    bool setPositionYForOriginalNode(const void* original, float y);
    bool setPositionZForOriginalNode(const void* original, float z);
    bool setRotationSkewForOriginalNode(const void* original, float x, float y);
    bool setSkewForOriginalNode(const void* original, float x, float y);
    bool setLocalZOrderForOriginalNode(const void* original, int zOrder);
    bool setTagForOriginalNode(const void* original, int tag);
    bool setNameForOriginalNode(const void* original, std::string_view name);
    bool setCameraMaskForOriginalNode(const void* original, unsigned short mask,
                                      bool applyChildren = true);
    bool setCascadeColorEnabledForOriginalNode(const void* original, bool enabled);
    bool setCascadeOpacityEnabledForOriginalNode(const void* original, bool enabled);
    bool setOpacityModifyRGBForOriginalNode(const void* original, bool enabled);
    bool setIgnoreAnchorPointForPosition(const void* original, bool ignore);
    // Apply one fully decoded original CCNode snapshot to its Axmol shadow.
    // The caller must supply values from verified original accessors; this
    // adapter deliberately does not inspect undocumented Cocos memory.
    bool synchronizeOriginalNodeState(const void* original,
                                      const compat::CocosNodeState& state);
    // Read back a complete Axmol shadow snapshot into a Cocos-neutral value
    // structure. This is useful for verified Cocos getter thunks and tests.
    bool snapshotShadowNodeStateForOriginal(
        const void* original, compat::CocosNodeState& destination) const;
    bool setVisibleForOriginalNode(const void* original, bool visible);
    bool setOpacityForOriginalNode(const void* original, std::uint8_t opacity);
    bool setColorForOriginalNode(const void* original, const ax::Color32& color);
    bool scheduleUpdateForOriginalNode(const void* original, int priority = 0);
    bool unscheduleUpdateForOriginalNode(const void* original);
    bool scheduleCallbackForOriginalNode(const void* original,
        std::function<void(float)> callback, float interval,
        unsigned int repeat, float delay, std::string_view key);
    bool scheduleOnceForOriginalNode(const void* original,
        std::function<void(float)> callback, float delay, std::string_view key);
    bool unscheduleCallbackForOriginalNode(const void* original, std::string_view key);
    bool unscheduleAllCallbacksForOriginalNode(const void* original);
    bool pauseOriginalNode(const void* original);
    bool resumeOriginalNode(const void* original);

    bool hasSimulationCallbacks() const noexcept;
    std::uint64_t frameIndex() const noexcept { return _frameIndex; }
    const core::Gd22StepPlan& lastStepPlan() const noexcept { return _lastPlan; }
    bool lastUpdateValid() const noexcept { return _lastUpdateValid; }

    Gd22AudioCompat& audio() noexcept { return _audio; }
    const Gd22AudioCompat& audio() const noexcept { return _audio; }

private:
    ax::Node* resolveOriginalNode(const void* original) const;

    Gd22AudioCompat _audio;

    // Registry outlives both adapters that reference it.
    compat::CocosNodeBindingRegistry _nodeBindings;
    Gd22PointerCompat _pointerCompat{_nodeBindings};
    compat::CocosNodeTreeCompat<ax::Node> _nodeTree{_nodeBindings};
    core::Gd22SimulationPipeline::PhaseCallbacks _callbacks{};
    gameplay::Gd22GameplayAdapterBundle _gameplayAdapters{};
    DeltaProvider _deltaProvider;
    TimewarpProvider _timewarpProvider;
    renderdata::MotionDepthProvider _motionDepth;
    core::Gd22StepPlan _lastPlan{};
    std::uint64_t _frameIndex{0};
    bool _lastUpdateValid{false};
};

} // namespace falkana::engine
