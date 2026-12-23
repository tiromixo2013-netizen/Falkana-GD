#include "AxmolGdLevelScene.h"

#include "Gd22081GlesAbiBridge.h"

#include "AxmolGdLevelLoader.h"
#include "AxmolTextureAssetLoader.h"
#include "AxmolTextureCompressionProbe.h"
#include "Gd22AxmolRuntime.h"
#include "Gd22SimulationPipeline.h"
#include "GdObjectSpriteCatalog.h"
#include "LevelSectionWindow.h"
#include "GdLevelSpatialIndex.h"
#include "ObjectSectionIndex.h"
#if FALKANA_ENABLE_PARALLEL_LEVEL_PREPROCESSING
#include "axmol/base/JobSystem.h"
#endif

#include "axmol/2d/Sprite.h"
#include "axmol/2d/SpriteBatchNode.h"
#include "axmol/2d/SpriteFrame.h"
#include "axmol/2d/SpriteFrameCache.h"
#include "axmol/base/Director.h"
#include "axmol/renderer/Renderer.h"
#include "axmol/2d/Label.h"

#include <algorithm>
#include <chrono>
#include <limits>
#include <string>
#include <string_view>
#include <thread>
#include <utility>
#include <vector>

namespace falkana::engine {
namespace {
#if FALKANA_ENABLE_PARALLEL_LEVEL_PREPROCESSING
ax::JobSystem& levelPreprocessJobs() {
    static ax::JobSystem jobs([] {
        const unsigned int reported = std::thread::hardware_concurrency();
        return static_cast<int>(reported > 1
            ? std::min<unsigned int>(7, reported - 1) : 1);
    }());
    return jobs;
}
#endif

struct PreparedRenderObject {
    std::string_view frameName{};
    float x{0.0f}, y{0.0f}, rotation{0.0f}, scale{0.0f};
    int z{0};
    bool flipX{false}, flipY{false}, hasRotation{false}, hasScale{false}, valid{false};
};

PreparedRenderObject prepareRenderObject(const gameplay::GdLevelObject& object,
                                         double x, double y,
                                         double worldToView) noexcept {
    PreparedRenderObject record;
    record.frameName = gameplay::GdObjectSpriteCatalog::frameForObjectId(
        object.objectId().value_or(-1));
    if (record.frameName.empty())
        return record;
    record.x = static_cast<float>(x * worldToView);
    record.y = static_cast<float>(y * worldToView) + 90.0f;
    record.flipX = object.integer(4).value_or(0) != 0;
    record.flipY = object.integer(5).value_or(0) != 0;
    if (const auto rotation = object.number(6)) {
        record.rotation = static_cast<float>(*rotation);
        record.hasRotation = true;
    }
    if (const auto scale = object.number(32)) {
        record.scale = static_cast<float>(*scale * worldToView);
        record.hasScale = true;
    }
    record.z = object.integer(25).value_or(object.integer(24).value_or(0));
    record.valid = true;
    return record;
}
} // namespace


bool AxmolGdLevelScene::installGameplayPhaseCallbacks(
    core::Gd22SimulationPipeline::PhaseCallbacks callbacks) {
    if (!_runtime || !core::Gd22SimulationPipeline::hasAllCallbacks(callbacks))
        return false;
    _runtime->setPhaseCallbacks(std::move(callbacks));
    return _runtime->hasSimulationCallbacks();
}

bool AxmolGdLevelScene::hasCompleteGameplayAdapter() const noexcept {
    return _runtime && _runtime->hasSimulationCallbacks();
}

bool AxmolGdLevelScene::installGameplayAdapters(
    gameplay::Gd22GameplayAdapterBundle::Providers providers) {
    return _runtime && _runtime->installGameplayAdapters(std::move(providers));
}

bool AxmolGdLevelScene::init() {
    if (!ax::Scene::init())
        return false;

    // Install the single runtime node into the real level scene, rather than
    // leaving Gd22AxmolRuntime behind in an unused boot-scene scaffold. The
    // node is ready to receive verified adapters, but no fake phase callbacks
    // are installed here.
    _runtime = Gd22AxmolRuntime::create();
    if (!_runtime)
        return false;
    addChild(_runtime, std::numeric_limits<int>::max());

    auto* director = ax::Director::getInstance();
    if (!director)
        return false;

    auto* frames = ax::SpriteFrameCache::getInstance();
    if (!frames)
        return false;

    // The package contains ASTC-only texture assets. Refuse to continue on a
    // device/driver that cannot sample ASTC rather than silently trying files
    // that were intentionally removed from the package.
    const auto textureStatus = AxmolTextureCompressionProbe::query();
    if (!textureStatus.capabilities.astcLdr) {
        auto error = ax::Label::createWithSystemFont(
            "Falkana requires Vulkan ASTC LDR texture support.",
            "sans-serif", 18.0f);
        if (error) {
            error->setPosition(director->getVisibleSize() * 0.5f);
            addChild(error);
        }
        return true;
    }
    const AxmolTextureAssetLoader textureLoader(textureStatus.capabilities);
    const auto loadAtlas = [&](std::string_view plist, std::string_view base) {
        std::string loadedPath;
        auto* texture = textureLoader.load(base, &loadedPath);
        if (!texture)
            return false;
        frames->addSpriteFramesWithFile(plist, texture);
        return true;
    };
    if (!loadAtlas("GJ_GameSheet.plist", "GJ_GameSheet") ||
        !loadAtlas("GJ_GameSheet02.plist", "GJ_GameSheet02")) {
        auto error = ax::Label::createWithSystemFont(
            "Could not load required ASTC sprite atlases.",
            "sans-serif", 18.0f);
        if (error) {
            error->setPosition(director->getVisibleSize() * 0.5f);
            addChild(error);
        }
        return true;
    }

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

    // Extract both coordinates in one pass. The same immutable buffers feed
    // the render/gameplay indexes and the level bounds diagnostics below.
    // The Axmol scene graph remains main-thread-only.
    const auto coordinatePrepStart = std::chrono::steady_clock::now();
    std::vector<double> xPositions(level.document.objects.size());
    std::vector<double> yPositions(level.document.objects.size());
    const std::size_t objectCount = level.document.objects.size();
#if FALKANA_ENABLE_PARALLEL_LEVEL_PREPROCESSING
    constexpr std::size_t parallelThreshold = 512;
    const unsigned int reportedHardwareThreads = std::thread::hardware_concurrency();
    const std::size_t availableWorkerThreads = reportedHardwareThreads > 1
        ? std::min<std::size_t>(7, reportedHardwareThreads - 1) : 1;
    if (objectCount >= parallelThreshold && availableWorkerThreads > 1) {
        auto& jobs = levelPreprocessJobs();
        const std::size_t chunkCount = std::min(availableWorkerThreads, objectCount);
        const std::size_t chunkSize = (objectCount + chunkCount - 1) / chunkCount;
        std::vector<ax::JobHandle> handles;
        handles.reserve(chunkCount);
        for (std::size_t chunk = 0; chunk < chunkCount; ++chunk) {
            const std::size_t begin = chunk * chunkSize;
            const std::size_t end = std::min(objectCount, begin + chunkSize);
            if (begin >= end) break;
            handles.emplace_back(jobs.enqueue([&, begin, end] {
                for (std::size_t i = begin; i < end; ++i) {
                    const auto& object = level.document.objects[i];
                    xPositions[i] = object.x().value_or(0.0);
                    yPositions[i] = object.y().value_or(0.0);
                }
            }));
        }
        bool allJobsCompleted = true;
        for (const auto& handle : handles) {
            handle.wait();
            allJobsCompleted = allJobsCompleted &&
                handle.status() == ax::JobStatus::Completed;
        }
        if (!allJobsCompleted) {
            for (std::size_t i = 0; i < objectCount; ++i) {
                const auto& object = level.document.objects[i];
                xPositions[i] = object.x().value_or(0.0);
                yPositions[i] = object.y().value_or(0.0);
            }
        }
    } else
#endif
    {
        for (std::size_t i = 0; i < objectCount; ++i) {
            const auto& object = level.document.objects[i];
            xPositions[i] = object.x().value_or(0.0);
            yPositions[i] = object.y().value_or(0.0);
        }
    }
    const double coordinatePrepMs = std::chrono::duration<double, std::milli>(
        std::chrono::steady_clock::now() - coordinatePrepStart).count();

    // Bounds are derived from the shared coordinate buffers so diagnostics do
    // not re-parse object properties or depend on the rendering candidate set.
    double minX = 0.0, maxX = 0.0, minY = 0.0, maxY = 0.0;
    if (!xPositions.empty()) {
        minX = maxX = xPositions.front();
        minY = maxY = yPositions.front();
        for (std::size_t i = 1; i < xPositions.size(); ++i) {
            minX = std::min(minX, xPositions[i]);
            maxX = std::max(maxX, xPositions[i]);
            minY = std::min(minY, yPositions[i]);
            maxY = std::max(maxY, yPositions[i]);
        }
    }

    auto levelSpatialIndex = std::make_unique<gameplay::GdLevelSpatialIndex>(100.0);
    if (!levelSpatialIndex->buildFromXPositions(xPositions))
        return false;
    _levelSpatialIndex = std::move(levelSpatialIndex);

    gameplay::ObjectSectionIndex sectionIndex(100.0);
    sectionIndex.build(xPositions);

    const auto visible = director->getVisibleSize();
    const auto origin = director->getVisibleOrigin();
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

    const std::size_t totalRenderCandidates = renderCandidates.size();
    std::size_t rendered = 0;
    std::size_t spriteBatchRuns = 0;
    std::size_t batchedSprites = 0;
    std::size_t missingFrames = 0;
    std::size_t mappedCandidates = 0;
    std::string firstMappedObject = "none";

    // Worker jobs prepare immutable draw records only. Sprite creation,
    // SpriteFrameCache access and scene-graph mutation stay on the main thread.
    const auto recordPrepStart = std::chrono::steady_clock::now();
    std::vector<PreparedRenderObject> prepared(renderCandidates.size());
#if FALKANA_ENABLE_PARALLEL_LEVEL_PREPROCESSING
    if (renderCandidates.size() >= parallelThreshold && availableWorkerThreads > 1) {
        auto& jobs = levelPreprocessJobs();
        const std::size_t chunkCount = std::min(availableWorkerThreads, renderCandidates.size());
        const std::size_t chunkSize = (renderCandidates.size() + chunkCount - 1) / chunkCount;
        std::vector<ax::JobHandle> handles;
        handles.reserve(chunkCount);
        for (std::size_t chunk = 0; chunk < chunkCount; ++chunk) {
            const std::size_t begin = chunk * chunkSize;
            const std::size_t end = std::min(renderCandidates.size(), begin + chunkSize);
            if (begin >= end) break;
            handles.emplace_back(jobs.enqueue([&, begin, end] {
                for (std::size_t i = begin; i < end; ++i) {
                    const auto objectIndex = renderCandidates[i];
                    if (objectIndex < objectCount)
                        prepared[i] = prepareRenderObject(level.document.objects[objectIndex],
                            xPositions[objectIndex], yPositions[objectIndex], worldToView);
                }
            }));
        }
        bool allJobsCompleted = true;
        for (const auto& handle : handles) {
            handle.wait();
            allJobsCompleted = allJobsCompleted &&
                handle.status() == ax::JobStatus::Completed;
        }
        if (!allJobsCompleted) {
            for (std::size_t i = 0; i < renderCandidates.size(); ++i) {
                const auto objectIndex = renderCandidates[i];
                if (objectIndex < objectCount)
                    prepared[i] = prepareRenderObject(level.document.objects[objectIndex],
                        xPositions[objectIndex], yPositions[objectIndex], worldToView);
            }
        }
    } else
#endif
    {
        for (std::size_t i = 0; i < renderCandidates.size(); ++i) {
            const auto objectIndex = renderCandidates[i];
            if (objectIndex < objectCount)
                prepared[i] = prepareRenderObject(level.document.objects[objectIndex],
                    xPositions[objectIndex], yPositions[objectIndex], worldToView);
        }
    }

    const double recordPrepMs = std::chrono::duration<double, std::milli>(
        std::chrono::steady_clock::now() - recordPrepStart).count();
    const auto spriteBuildStart = std::chrono::steady_clock::now();

    // Resolve frame pointers on the render thread. SpriteFrameCache is not
    // touched by preprocessing workers.
    std::vector<ax::SpriteFrame*> resolvedFrames(prepared.size(), nullptr);
    for (std::size_t i = 0; i < prepared.size(); ++i) {
        const auto& record = prepared[i];
        if (!record.valid) continue;
        ++mappedCandidates;
        if (firstMappedObject == "none") {
            const auto objectIndex = renderCandidates[i];
            const int objectId = level.document.objects[objectIndex].objectId().value_or(-1);
            firstMappedObject = "id=" + std::to_string(objectId) +
                " x=" + std::to_string(xPositions[objectIndex]) +
                " y=" + std::to_string(yPositions[objectIndex]);
        }
        resolvedFrames[i] = frames->getSpriteFrameByName(record.frameName);
        if (!resolvedFrames[i]) ++missingFrames;
    }

    // Candidate indices and coordinate staging are no longer needed after
    // frame resolution. Release their capacity before allocating scene sprites
    // to reduce peak CPU-side RAM during level construction.
    std::vector<std::size_t>().swap(renderCandidates);
    std::vector<double>().swap(xPositions);
    std::vector<double>().swap(yPositions);

    const auto applySpriteRecord = [&](ax::Sprite* sprite, const PreparedRenderObject& record) {
        sprite->setPosition(origin + ax::Vec2(record.x, record.y));
        if (record.hasScale) sprite->setScale(record.scale);
        else sprite->setScale(sprite->getScale() * static_cast<float>(worldToView));
        if (record.flipX) sprite->setFlippedX(true);
        if (record.flipY) sprite->setFlippedY(true);
        if (record.hasRotation) sprite->setRotation(record.rotation);
    };

    // Batch only adjacent sprites with the same atlas texture and exact Z.
    // This preserves sibling ordering across batch boundaries and avoids
    // changing alpha/blend/material state. All SpriteBatchNode operations
    // remain on the render thread.
    for (std::size_t i = 0; i < prepared.size();) {
        if (!resolvedFrames[i]) {
            ++i;
            continue;
        }

        auto* firstFrame = resolvedFrames[i];
        auto* texture = firstFrame->getTexture();
        const int batchZ = prepared[i].z;
        std::size_t runEnd = i + 1;
        while (runEnd < prepared.size() && resolvedFrames[runEnd] &&
               resolvedFrames[runEnd]->getTexture() == texture &&
               prepared[runEnd].z == batchZ) {
            ++runEnd;
        }

        const std::size_t runCount = runEnd - i;
        auto* batch = runCount > 1
            ? ax::SpriteBatchNode::createWithTexture(texture, static_cast<ssize_t>(runCount))
            : nullptr;
        std::vector<std::pair<std::size_t, ax::Sprite*>> runSprites;
        runSprites.reserve(runCount);
        bool allSpritesCreated = true;
        for (std::size_t j = i; j < runEnd; ++j) {
            auto* sprite = ax::Sprite::createWithSpriteFrame(resolvedFrames[j]);
            if (!sprite) {
                allSpritesCreated = false;
                continue;
            }
            applySpriteRecord(sprite, prepared[j]);
            runSprites.emplace_back(j, sprite);
        }

        if (batch && allSpritesCreated && runSprites.size() == runCount) {
            for (const auto& entry : runSprites) {
                auto* sprite = entry.second;
                sprite->setLocalZOrder(0);
                batch->addChild(sprite, 0, -1);
            }
            batch->setLocalZOrder(batchZ);
            addChild(batch);
            ++spriteBatchRuns;
            batchedSprites += runCount;
            rendered += runCount;
        } else {
            // Safe fallback for unsupported or failed batch creation.
            for (const auto& entry : runSprites) {
                auto* sprite = entry.second;
                sprite->setLocalZOrder(prepared[entry.first].z);
                addChild(sprite);
                ++rendered;
            }
        }
        i = runEnd;
    }

    const double spriteBuildMs = std::chrono::duration<double, std::milli>(
        std::chrono::steady_clock::now() - spriteBuildStart).count();

    // Prepared CPU records are consumed; free their backing allocation before
    // creating diagnostic labels and entering the steady-state scene.
    std::vector<PreparedRenderObject>().swap(prepared);
    std::vector<ax::SpriteFrame*>().swap(resolvedFrames);

    auto title = ax::Label::createWithSystemFont(
        "Geometry Dash 2.2081 - Level 1", "sans-serif", 20.0f);
    auto status = ax::Label::createWithSystemFont(
        "Objects: " + std::to_string(objectCount) +
        " | Candidates: " + std::to_string(totalRenderCandidates) +
        " | Mapped: " + std::to_string(mappedCandidates) +
        " | Drawn: " + std::to_string(rendered) +
        " | Batch runs: " + std::to_string(spriteBatchRuns) +
        " | Batched sprites: " + std::to_string(batchedSprites) +
        " | Missing: " + std::to_string(missingFrames),
        "sans-serif", 12.0f);
    auto diagnostics = ax::Label::createWithSystemFont(
        "Bounds X[" + std::to_string(minX) + "," + std::to_string(maxX) +
        "] Y[" + std::to_string(minY) + "," + std::to_string(maxY) +
        "] | First: " + firstMappedObject +
        " | CPU prep(ms): coords=" + std::to_string(coordinatePrepMs) +
        " records=" + std::to_string(recordPrepMs) +
        " sprites=" + std::to_string(spriteBuildMs),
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

    // Keep the decoded source objects alive for live gameplay providers.
    // The spatial index stores source indices, so both structures must share
    // this immutable document for the entire PlayLayer lifetime.
    _levelDocument = std::make_unique<gameplay::GdLevelDocument>(
        std::move(level.document));
    return true;
}

void AxmolGdLevelScene::update(float delta) {
    ax::Scene::update(delta);
    auto* director = ax::Director::getInstance();
    auto* renderer = director ? director->getRenderer() : nullptr;
    if (!renderer)
        return;

    // If the original game shared object is loaded by the Android host,
    // redirect its supported GLES PLT/GOT imports to Falkana's ABI thunks.
    // Retry until the loader has actually brought that SONAME into the process.
    static bool originalGlesImportsBound = false;
    if (!originalGlesImportsBound) {
        unsigned int patchedImports = 0;
        if (falkanaBindGlesImportsForLibrary("libcocos2dcpp.so", &patchedImports)) {
            originalGlesImportsBound = true;
            AXLOGI("Falkana redirected {} original GD GLES imports to Vulkan ABI thunks.",
                   patchedImports);
        }
    }

    // Drain original-GD ABI commands through Axmol's active Vulkan frame.
    (void)Gd22081GlesAbiBridge::instance().scheduleFrame(*renderer);
    if (!_renderStatsLabel)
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

bool AxmolGdLevelScene::queryCollisionCandidates(
    const gameplay::Rect& playerBounds, double sweepDeltaX,
    double broadPhasePadding, double maxObjectReach,
    std::vector<std::size_t>& output) const {
    if (!_levelSpatialIndex)
        return false;
    return _levelSpatialIndex->queryCollisionCandidates(
        playerBounds, sweepDeltaX, broadPhasePadding, maxObjectReach, output);
}

} // namespace falkana::engine
