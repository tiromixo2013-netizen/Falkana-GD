#include "falkana/axmol/adapter.hpp"

#include <type_traits>

static_assert(std::is_same_v<falkana::axmol_adapter::Point, ax::Vec2>);
static_assert(std::is_same_v<falkana::axmol_adapter::Size, ax::Size>);
static_assert(std::is_same_v<falkana::axmol_adapter::Rect, ax::Rect>);
static_assert(std::is_same_v<falkana::axmol_adapter::Node, ax::Node>);
static_assert(std::is_same_v<falkana::axmol_adapter::Layer, ax::Layer>);
static_assert(std::is_same_v<falkana::axmol_adapter::Scene, ax::Scene>);
static_assert(std::is_same_v<falkana::axmol_adapter::Sprite, ax::Sprite>);
static_assert(std::is_same_v<falkana::axmol_adapter::Director, ax::Director>);

namespace falkana::axmol_adapter {

runtime::WorkerPool& workerPool() {
    static runtime::WorkerPool pool(runtime::WorkerPool::Options{});
    return pool;
}

std::size_t workerThreadCount() noexcept {
    return workerPool().workerCount();
}

gameplay::PlayLayerResetResult finishPlayLayerReset(
    ax::Node& sceneRoot, gameplay::GameObjectSectionIndex& sectionIndex,
    std::function<void()> continueResetAfterSectionSort) {
    gameplay::PlayLayerResetCallbacks callbacks;
    callbacks.sortSceneChildren = [&sceneRoot] { sortChildren(sceneRoot); };
    callbacks.sectionIndex = &sectionIndex;
    callbacks.continueResetAfterSectionSort =
        std::move(continueResetAfterSectionSort);
    return gameplay::PlayLayerLifecycle::finishReset(callbacks);
}

gameplay::MotionDepthFrame prepareMotionDepthFrame(
    std::uint32_t frameIndex, std::uint32_t viewportWidth,
    std::uint32_t viewportHeight,
    const std::vector<gameplay::MotionDepthInput>& snapshots,
    std::size_t minimumParallelCount) {
    return gameplay::MotionDepthPipeline::build(
        frameIndex, viewportWidth, viewportHeight, snapshots,
        &workerPool(), minimumParallelCount);
}
void axmolAdapterCompileProbe() noexcept {
    const auto a = point(2.0f, 3.0f);
    const auto b = point(4.0f, 5.0f);
    const auto c = normalized(componentMultiply(a, b));
    (void)length(c);
    (void)distance(a, b);
    (void)clamped(c, a, b);
    (void)size(10.0f, 20.0f);
    (void)rect(0.0f, 0.0f, 10.0f, 20.0f);
    (void)delay(0.1f);
    (void)callback([] {});
    (void)scaleTo(0.2f, 1.0f, 1.0f);
    (void)hide();
    (void)sprite("slidergroove2.png");
    if (auto* instance = director()) {
        (void)canvasSize(*instance);
        (void)pixelCanvasSize(*instance);
        (void)visibleSize(*instance);
        (void)visibleOrigin(*instance);
        (void)screenRight(*instance);
    }
    if (auto* cache = textureCache()) (void)loadTexture(*cache, "slidergroove2.png");
    auto* parent = Node::create();
    auto* child = Node::create();
    if (parent && child) {
        parent->addChild(child, 3, 77);
        setPosition(*child, point(12.0f, 18.0f));
        (void)position(*child);
        (void)actionByTag(*child, 5);
        stopActionByTag(*child, 5);
        setScale(*child, 1.25f);
        setScale(*child, 1.0f, 1.5f);
        setRotation(*child, 45.0f);
        (void)rotation(*child);
        setVisible(*child, true);
        (void)visible(*child);
        setOpacity(*child, 192);
        (void)opacity(*child);
        (void)toWorld(*child, point(1.0f, 2.0f));
        (void)toLocal(*child, point(1.0f, 2.0f));
        (void)childrenSnapshot(*parent);
        (void)childByTag(*parent, 77);
        setDrawOrder(*child, 4);
        (void)drawOrder(*child);
        stopAll(*child);
        scheduleUpdate(*child);
        sortChildren(*parent);
        removeChildByTag(*parent, 77, false);
        removeAllChildren(*parent, true);
        detach(*child, false);
    }
}
} // namespace falkana::axmol_adapter
