#include "AxmolGdLevelScene.h"

#include "AxmolGdLevelLoader.h"
#include "GdObjectSpriteCatalog.h"
#include "LevelSectionWindow.h"
#include "GdLevelSpatialIndex.h"
#include "ObjectSectionIndex.h"
#if FALKANA_ENABLE_PARALLEL_LEVEL_PREPROCESSING
#include "axmol/base/JobSystem.h"
#endif

#include "axmol/2d/Sprite.h"
#include "axmol/2d/SpriteFrameCache.h"
#include "axmol/base/Director.h"
#include "axmol/renderer/Renderer.h"
#include "axmol/2d/Label.h"

#include <algorithm>
#include <string>
#include <thread>
#include <utility>
#include <vector>

namespace falkana::engine {

bool AxmolGdLevelScene::init() {
    if (!ax::Scene::init())
        return false;

    auto* director = ax::Director::getInstance();
    if (!director)
        return false;

    auto* frames = ax::SpriteFrameCache::getInstance();
    if (!frames)
        return false;

    // These are the exact original atlas/plist pairs from the 2.2081 APK.
    frames->addSpriteFramesWithFile("GJ_GameSheet.plist");
    frames->addSpriteFramesWithFile("GJ_GameSheet02.plist");

    auto level = AxmolGdLevelLoader::loadBuiltIn(1);
    if (!level) {
        auto error = ax::Label::createWithSystemFont(
            "Could not load original GD Level 1: " + level.error,
            "sans-serif", 18.0f);
        if (error) {
            error->setPosition(director->getVisibleSize() * 0.5f);
            addChild(error);
        }
        return true;
    }

    // CPU-only coordinate extraction is selectable so Release A/B builds can
    // isolate the one-time Axmol JobSystem preprocessing cost. The pool may
    // use up to seven workers (plus this caller) when the OS reports eight
    // logical CPUs; it is not a claim that gameplay physics or rendering is
    // already parallel. Axmol scene graph and rendering APIs remain on the
    // main/render thread in both modes.
    std::vector<double> xPositions(level.document.objects.size());
    const std::size_t objectCount = level.document.objects.size();
#if FALKANA_ENABLE_PARALLEL_LEVEL_PREPROCESSING
    constexpr std::size_t parallelThreshold = 512;
    constexpr std::size_t maxWorkerThreads = 7; // reserve one logical CPU for the caller/OS
    const unsigned int reportedHardwareThreads = std::thread::hardware_concurrency();
    const std::size_t availableWorkerThreads = reportedHardwareThreads > 1
        ? std::min<std::size_t>(maxWorkerThreads, reportedHardwareThreads - 1)
        : 1;
    if (objectCount >= parallelThreshold && availableWorkerThreads > 1) {
        // Use Axmol's persistent native pool, sized once from the device's
        // reported logical CPU count. Workers only read immutable parsed
        // objects and write disjoint xPositions ranges; the main thread joins
        // before indexing or touching the scene graph. No CPU affinity is
        // forced: Android's scheduler remains free to place workers on LITTLE
        // or big cores and migrate them under thermal/power constraints.
        static ax::JobSystem jobs(static_cast<int>(availableWorkerThreads));
        const std::size_t chunkCount = std::min(availableWorkerThreads, objectCount);
        const std::size_t chunkSize =
            (objectCount + chunkCount - 1) / chunkCount;
        std::vector<ax::JobHandle> handles;
        handles.reserve(chunkCount);
        for (std::size_t chunk = 0; chunk < chunkCount; ++chunk) {
            const std::size_t begin = chunk * chunkSize;
            const std::size_t end = std::min(objectCount, begin + chunkSize);
            if (begin >= end)
                break;
            handles.emplace_back(jobs.enqueue([&, begin, end] {
                for (std::size_t i = begin; i < end; ++i)
                    xPositions[i] = level.document.objects[i].x().value_or(0.0);
            }));
        }
        bool allJobsCompleted = true;
        for (const auto& handle : handles) {
            handle.wait();
            allJobsCompleted = allJobsCompleted &&
                handle.status() == ax::JobStatus::Completed;
        }
        if (!allJobsCompleted) {
            for (std::size_t i = 0; i < objectCount; ++i)
                xPositions[i] = level.document.objects[i].x().value_or(0.0);
        }
    } else
#endif
    {
        for (std::size_t i = 0; i < objectCount; ++i)
            xPositions[i] = level.document.objects[i].x().value_or(0.0);
    }

    // Both gameplay and render section indexes consume the same completed
    // coordinate buffer. This avoids a second serial object-property scan
    // after the parallel preprocessing pass.
    auto levelSpatialIndex = std::make_unique<gameplay::GdLevelSpatialIndex>(100.0);
    if (!levelSpatialIndex->buildFromXPositions(xPositions))
        return false;
    _levelSpatialIndex = std::move(levelSpatialIndex);

    gameplay::ObjectSectionIndex sectionIndex(100.0);
    sectionIndex.build(xPositions);

    const auto visible = director->getVisibleSize();
    const auto origin = director->getVisibleOrigin();
    // GD level coordinates are wider than the 480-point Axmol design view.
    // Use a 1200-unit initial world window and map it into the 480-point view.
    constexpr double initialWorldWidth = 1200.0;
    const double worldToView = static_cast<double>(visible.width) / initialWorldWidth;
    const double cameraLeft = 0.0;
    const double cameraRight = static_cast<double>(visible.width) / worldToView;
    const auto window = gameplay::LevelSectionWindow::build(
        cameraLeft, cameraRight, 120.0, 100.0,
        sectionIndex.sectionCount(), 2, 120.0, 240.0);

    std::vector<std::size_t> renderCandidates;
    if (!gameplay::LevelSectionWindow::appendRenderCandidates(
            window, sectionIndex, renderCandidates))
        return false;

    std::size_t rendered = 0;
    std::size_t missingFrames = 0;
    std::size_t mappedCandidates = 0;
    std::string firstMappedObject = "none";
    double minX = level.document.objects.empty() ? 0.0 : level.document.objects.front().x().value_or(0.0);
    double maxX = minX;
    double minY = level.document.objects.empty() ? 0.0 : level.document.objects.front().y().value_or(0.0);
    double maxY = minY;
    for (const auto& object : level.document.objects) {
        const double x = object.x().value_or(0.0);
        const double y = object.y().value_or(0.0);
        minX = std::min(minX, x);
        maxX = std::max(maxX, x);
        minY = std::min(minY, y);
        maxY = std::max(maxY, y);
    }
    for (const auto index : renderCandidates) {
        if (index >= level.document.objects.size())
            continue;

        const auto& object = level.document.objects[index];
        const int objectId = object.objectId().value_or(-1);
        const auto frameName = gameplay::GdObjectSpriteCatalog::frameForObjectId(objectId);
        if (frameName.empty())
            continue; // triggers/editor-only IDs are retained in the document, not drawn here
        ++mappedCandidates;
        if (firstMappedObject == "none") {
            firstMappedObject = "id=" + std::to_string(objectId) +
                " x=" + std::to_string(object.x().value_or(0.0)) +
                " y=" + std::to_string(object.y().value_or(0.0));
        }

        if (!frames->getSpriteFrameByName(frameName)) {
            ++missingFrames;
            continue;
        }

        auto* sprite = ax::Sprite::createWithSpriteFrameName(frameName);
        if (!sprite)
            continue;

        const float x = static_cast<float>(object.x().value_or(0.0) * worldToView);
        // Convert original GD world coordinates into the current 480x320
        // Axmol view. Keep the vertical baseline offset in view coordinates.
        const float y = static_cast<float>(object.y().value_or(0.0) * worldToView) + 90.0f;
        sprite->setPosition(origin + ax::Vec2(x, y));
        sprite->setScale(sprite->getScale() * static_cast<float>(worldToView));

        if (const auto flipX = object.integer(4); flipX && *flipX != 0)
            sprite->setFlippedX(true);
        if (const auto flipY = object.integer(5); flipY && *flipY != 0)
            sprite->setFlippedY(true);
        if (const auto rotation = object.number(6))
            sprite->setRotation(static_cast<float>(*rotation));
        if (const auto scale = object.number(32))
            sprite->setScale(static_cast<float>(*scale * worldToView));

        const int z = object.integer(25).value_or(object.integer(24).value_or(0));
        sprite->setLocalZOrder(z);
        addChild(sprite);
        ++rendered;
    }

    auto title = ax::Label::createWithSystemFont(
        "Geometry Dash 2.2081 - Level 1", "sans-serif", 20.0f);
    auto status = ax::Label::createWithSystemFont(
        "Objects: " + std::to_string(level.document.objects.size()) +
        " | Candidates: " + std::to_string(renderCandidates.size()) +
        " | Mapped: " + std::to_string(mappedCandidates) +
        " | Drawn: " + std::to_string(rendered) +
        " | Missing: " + std::to_string(missingFrames),
        "sans-serif", 12.0f);
    auto diagnostics = ax::Label::createWithSystemFont(
        "Bounds X[" + std::to_string(minX) + "," + std::to_string(maxX) +
        "] Y[" + std::to_string(minY) + "," + std::to_string(maxY) +
        "] | First: " + firstMappedObject,
        "sans-serif", 10.0f);
    if (title && status && diagnostics) {
        title->setAnchorPoint({0.0f, 1.0f});
        status->setAnchorPoint({0.0f, 1.0f});
        diagnostics->setAnchorPoint({0.0f, 1.0f});
        title->setPosition(origin + ax::Vec2(16.0f, visible.height - 14.0f));
        status->setPosition(origin + ax::Vec2(16.0f, visible.height - 42.0f));
        diagnostics->setPosition(origin + ax::Vec2(16.0f, visible.height - 60.0f));
        title->setLocalZOrder(100000);
        status->setLocalZOrder(100000);
        diagnostics->setLocalZOrder(100000);
        addChild(title);
        addChild(status);
        addChild(diagnostics);
    }

    // Axmol clears renderer counters immediately after Scene::tick() and
    // before rendering. Reading them in update() therefore captures the
    // previous completed frame, giving us real draw-batch/vertex telemetry.
    _renderStatsLabel = ax::Label::createWithSystemFont(
        "Previous frame: draw batches pending", "sans-serif", 10.0f);
    if (_renderStatsLabel) {
        _renderStatsLabel->setAnchorPoint({0.0f, 1.0f});
        _renderStatsLabel->setPosition(origin + ax::Vec2(16.0f, visible.height - 76.0f));
        _renderStatsLabel->setLocalZOrder(100000);
        addChild(_renderStatsLabel);
        scheduleUpdate();
    }

    _renderedSpriteCount = rendered;
    return true;
}

void AxmolGdLevelScene::update(float delta) {
    ax::Scene::update(delta);
    if (!_renderStatsLabel)
        return;
    auto* director = ax::Director::getInstance();
    auto* renderer = director ? director->getRenderer() : nullptr;
    if (!renderer)
        return;

    _renderStatsLabel->setString(
        "Previous frame: batches=" + std::to_string(renderer->getDrawnBatches()) +
        " | vertices=" + std::to_string(renderer->getDrawnVertices()) +
        " | sprites=" + std::to_string(_renderedSpriteCount));
}

bool AxmolGdLevelScene::queryCollisionCandidates(
    double playerWorldX, double collisionBehind, double collisionAhead,
    std::vector<std::size_t>& output) const {
    if (!_levelSpatialIndex)
        return false;
    return _levelSpatialIndex->queryCollisionCandidates(
        playerWorldX, collisionBehind, collisionAhead, output);
}

} // namespace falkana::engine
