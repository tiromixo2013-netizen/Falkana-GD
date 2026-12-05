#include "AxmolGdLevelScene.h"

#include "AxmolGdLevelLoader.h"
#include "Gd22AxmolRuntime.h"
#include "GdObjectSpriteCatalog.h"
#include "GdRenderObjectTransform.h"
#include "GdRenderBatchPlanner.h"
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
#include "axmol/renderer/Texture2D.h"
#include "axmol/2d/Label.h"
#include "axmol/2d/Menu.h"
#include "axmol/base/UserDefault.h"

#include <algorithm>
#include <chrono>
#include <cstdint>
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
                                         double cameraLeft,
                                         double worldToView) noexcept {
    PreparedRenderObject record;
    record.frameName = gameplay::GdObjectSpriteCatalog::frameForObjectId(
        object.objectId().value_or(-1));
    if (record.frameName.empty())
        return record;
    const auto transform = gameplay::GdRenderObjectTransform::fromObject(
        object, x, y, cameraLeft, worldToView, 90.0);
    record.x = transform.x;
    record.y = transform.y;
    record.rotation = transform.rotation;
    record.scale = transform.scale;
    record.z = transform.z;
    record.flipX = transform.flipX;
    record.flipY = transform.flipY;
    record.hasRotation = transform.hasRotation;
    record.hasScale = transform.hasScale;
    record.valid = transform.valid;
    return record;
}
} // namespace


bool AxmolGdLevelScene::init() {
    if (!ax::Scene::init())
        return false;

    auto* director = ax::Director::getInstance();
    if (!director)
        return false;

    auto* preferences = ax::UserDefault::getInstance();
    _showFps = preferences->getBoolForKey("falkana.graphics.show_fps", false);
    _fpsLimit = preferences->getIntegerForKey("falkana.graphics.fps_limit", 60);
    _textureFilterNearest = preferences->getIntegerForKey("falkana.graphics.texture_filter", 0) == 1;
    if (_fpsLimit != 30 && _fpsLimit != 60 && _fpsLimit != 90 && _fpsLimit != 120)
        _fpsLimit = 60;
    director->setStatsDisplay(_showFps);
    director->setAnimationInterval(1.0f / static_cast<float>(_fpsLimit));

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

    // The active level scene owns the GD22 runtime host. It remains safely
    // gated until every original update phase has a real implementation;
    // no placeholder callbacks are installed here.
    _simulationRuntime = Gd22AxmolRuntime::create();
    if (!_simulationRuntime)
        return false;
    addChild(_simulationRuntime);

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
                            xPositions[objectIndex], yPositions[objectIndex], cameraLeft, worldToView);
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
                        xPositions[objectIndex], yPositions[objectIndex], cameraLeft, worldToView);
            }
        }
    } else
#endif
    {
        for (std::size_t i = 0; i < renderCandidates.size(); ++i) {
            const auto objectIndex = renderCandidates[i];
            if (objectIndex < objectCount)
                prepared[i] = prepareRenderObject(level.document.objects[objectIndex],
                    xPositions[objectIndex], yPositions[objectIndex], cameraLeft, worldToView);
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
        else {
            auto* texture = resolvedFrames[i]->getTexture();
            if (texture && std::find(_levelTextures.begin(), _levelTextures.end(), texture) == _levelTextures.end()) {
                _levelTextures.push_back(texture);
                if (_textureFilterNearest) texture->setAliasTexParameters();
                else texture->setAntiAliasTexParameters();
            }
        }
    }

    // Candidate indices and coordinate staging are no longer needed after
    // frame resolution. Release their capacity before allocating scene sprites
    // to reduce peak CPU-side RAM during level construction.
    std::vector<std::size_t>().swap(renderCandidates);
    std::vector<double>().swap(xPositions);    std::vector<double>().swap(yPositions);

    const auto applySpriteRecord = [&](ax::Sprite* sprite, const PreparedRenderObject& record) {
        sprite->setPosition(origin + ax::Vec2(record.x, record.y));
        if (record.hasScale) sprite->setScale(record.scale);
        else sprite->setScale(sprite->getScale() * static_cast<float>(worldToView));
        if (record.flipX) sprite->setFlippedX(true);
        if (record.flipY) sprite->setFlippedY(true);
        if (record.hasRotation) sprite->setRotation(record.rotation);
    };

    // The tested core planner creates stable adjacent material runs. The
    // Axmol adapter further splits each run at exact Z boundaries so sibling
    // order remains unchanged for transparent sprites.
    std::vector<gameplay::GdRenderBatchCandidate> batchCandidates;
    batchCandidates.reserve(resolvedFrames.size());
    for (auto* frame : resolvedFrames) {
        const auto* texture = frame ? frame->getTexture() : nullptr;
        batchCandidates.push_back({
            static_cast<std::uint64_t>(reinterpret_cast<std::uintptr_t>(texture)),
            frame != nullptr && texture != nullptr
        });
    }
    std::vector<gameplay::GdRenderBatchRun> batchRuns;
    const std::size_t maxBatchInstances =
        std::max<std::size_t>(1, resolvedFrames.size());
    const bool batchPlanValid = gameplay::GdRenderBatchPlanner::build(
        batchCandidates, maxBatchInstances, batchRuns);

    const auto drawUnbatched = [&](std::size_t index) {
        if (!resolvedFrames[index]) return;
        auto* sprite = ax::Sprite::createWithSpriteFrame(resolvedFrames[index]);
        if (!sprite) return;
        applySpriteRecord(sprite, prepared[index]);
        sprite->setLocalZOrder(prepared[index].z);
        addChild(sprite);
        ++rendered;
    };

    if (!batchPlanValid) {
        for (std::size_t i = 0; i < resolvedFrames.size(); ++i)
            drawUnbatched(i);
    } else {
        for (const auto& materialRun : batchRuns) {
            const std::size_t runEnd = materialRun.first + materialRun.count;
            for (std::size_t i = materialRun.first; i < runEnd;) {
                const auto* texture = resolvedFrames[i]->getTexture();
                const int batchZ = prepared[i].z;
                std::size_t zRunEnd = i + 1;
                while (zRunEnd < runEnd &&
                       resolvedFrames[zRunEnd]->getTexture() == texture &&
                       prepared[zRunEnd].z == batchZ) {
                    ++zRunEnd;
                }

                const std::size_t runCount = zRunEnd - i;
                auto* batch = runCount > 1
                    ? ax::SpriteBatchNode::createWithTexture(
                        resolvedFrames[i]->getTexture(),
                        static_cast<ssize_t>(runCount))
                    : nullptr;
                std::vector<std::pair<std::size_t, ax::Sprite*>> runSprites;
                runSprites.reserve(runCount);
                bool allSpritesCreated = true;
                for (std::size_t j = i; j < zRunEnd; ++j) {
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
                        entry.second->setLocalZOrder(0);
                        batch->addChild(entry.second, 0, -1);
                    }
                    batch->setLocalZOrder(batchZ);
                    addChild(batch);
                    ++spriteBatchRuns;
                    batchedSprites += runCount;
                    rendered += runCount;
                } else {
                    for (const auto& entry : runSprites) {
                        entry.second->setLocalZOrder(prepared[entry.first].z);
                        addChild(entry.second);
                        ++rendered;
                    }
                }
                i = zRunEnd;
            }
        }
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

    // Settings entry point, matching Geometry Dash's Options -> Graphics flow.
    // The Graphics submenu contains only controls backed by live Axmol APIs.
    ax::MenuItemFont::setFontSize(15);
    _settingsItem = ax::MenuItemFont::create("Settings", [this](ax::Object*) {
        toggleSettingsMenu();
    });
    _graphicsItem = ax::MenuItemFont::create("Graphics", [this](ax::Object*) {
        openGraphicsMenu();
    });
    _fpsDisplayItem = ax::MenuItemFont::create("", [this](ax::Object*) {
        toggleFpsDisplay();
    });
    _fpsLimitItem = ax::MenuItemFont::create("", [this](ax::Object*) {
        cycleFpsLimit();
    });
    _textureFilterItem = ax::MenuItemFont::create("", [this](ax::Object*) {
        cycleTextureFilter();
    });
    _graphicsBackItem = ax::MenuItemFont::create("Back", [this](ax::Object*) {
        closeGraphicsMenu();
    });

    _settingsMenu = ax::Menu::create(_settingsItem, _graphicsItem, nullptr);
    _graphicsMenu = ax::Menu::create(
        _fpsDisplayItem, _fpsLimitItem, _textureFilterItem, _graphicsBackItem, nullptr);
    _graphicsTitleLabel = ax::Label::createWithSystemFont("GRAPHICS", "sans-serif", 16.0f);
    _resolutionInfoLabel = ax::Label::createWithSystemFont(
        "Resolution: Native device output (fixed)", "sans-serif", 10.0f);
    if (_settingsItem && _graphicsItem && _fpsDisplayItem && _fpsLimitItem &&
        _textureFilterItem && _graphicsBackItem && _settingsMenu && _graphicsMenu &&
        _graphicsTitleLabel && _resolutionInfoLabel) {
        _settingsMenu->alignItemsVerticallyWithPadding(7.0f);
        _settingsMenu->setPosition(origin + ax::Vec2(visible.width * 0.5f, 34.0f));
        _settingsMenu->setLocalZOrder(100002);
        _graphicsMenu->alignItemsVerticallyWithPadding(6.0f);
        _graphicsMenu->setPosition(origin + ax::Vec2(visible.width * 0.5f, 83.0f));
        _graphicsMenu->setLocalZOrder(100003);
        _graphicsItem->setVisible(false);
        _graphicsMenu->setVisible(false);
        _graphicsTitleLabel->setPosition(origin + ax::Vec2(visible.width * 0.5f, visible.height - 96.0f));
        _graphicsTitleLabel->setLocalZOrder(100003);
        _graphicsTitleLabel->setVisible(false);
        _resolutionInfoLabel->setPosition(origin + ax::Vec2(visible.width * 0.5f, visible.height - 112.0f));
        _resolutionInfoLabel->setLocalZOrder(100003);
        _resolutionInfoLabel->setVisible(false);
        addChild(_graphicsTitleLabel);
        addChild(_resolutionInfoLabel);
        addChild(_settingsMenu);
        addChild(_graphicsMenu);
        refreshGraphicsMenu();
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

    const bool simulationReady =
        _simulationRuntime && _simulationRuntime->hasSimulationCallbacks();
    _renderStatsLabel->setString(
        "Previous frame: batches=" + std::to_string(renderer->getDrawnBatches()) +
        " | vertices=" + std::to_string(renderer->getDrawnVertices()) +
        " | sprites=" + std::to_string(_renderedSpriteCount) +
        " | GD22 simulation=" + (simulationReady ? "READY" : "WAITING: phase callbacks"));
}

bool AxmolGdLevelScene::queryCollisionCandidates(
    double playerWorldX, double collisionBehind, double collisionAhead,
    std::vector<std::size_t>& output) const {
    if (!_levelSpatialIndex)
        return false;
    return _levelSpatialIndex->queryCollisionCandidates(
        playerWorldX, collisionBehind, collisionAhead, output);
}

void AxmolGdLevelScene::toggleSettingsMenu() {
    if (_graphicsMenuOpen) {
        closeGraphicsMenu();
        return;
    }
    _settingsMenuExpanded = !_settingsMenuExpanded;
    if (_graphicsItem)
        _graphicsItem->setVisible(_settingsMenuExpanded);
    if (_settingsMenu)
        _settingsMenu->alignItemsVerticallyWithPadding(7.0f);
}

void AxmolGdLevelScene::openGraphicsMenu() {
    _graphicsMenuOpen = true;
    if (_settingsMenu) _settingsMenu->setVisible(false);
    if (_graphicsMenu) _graphicsMenu->setVisible(true);
    if (_graphicsTitleLabel) _graphicsTitleLabel->setVisible(true);
    if (_resolutionInfoLabel) _resolutionInfoLabel->setVisible(true);
    refreshGraphicsMenu();
}

void AxmolGdLevelScene::closeGraphicsMenu() {
    _graphicsMenuOpen = false;
    _settingsMenuExpanded = true;
    if (_graphicsMenu) _graphicsMenu->setVisible(false);
    if (_graphicsTitleLabel) _graphicsTitleLabel->setVisible(false);
    if (_resolutionInfoLabel) _resolutionInfoLabel->setVisible(false);
    if (_graphicsItem) _graphicsItem->setVisible(true);
    if (_settingsMenu) {
        _settingsMenu->setVisible(true);
        _settingsMenu->alignItemsVerticallyWithPadding(7.0f);
    }
}

void AxmolGdLevelScene::refreshGraphicsMenu() {
    if (_fpsDisplayItem)
        _fpsDisplayItem->setString(std::string("Show FPS: ") + (_showFps ? "ON" : "OFF"));
    if (_fpsLimitItem)
        _fpsLimitItem->setString("FPS Limit: " + std::to_string(_fpsLimit));
    if (_textureFilterItem)
        _textureFilterItem->setString(std::string("Texture Filter: ") + (_textureFilterNearest ? "Nearest" : "Linear"));
    auto* director = ax::Director::getInstance();
    if (director) {
        director->setStatsDisplay(_showFps);
        director->setAnimationInterval(1.0f / static_cast<float>(_fpsLimit));
    }
}

void AxmolGdLevelScene::toggleFpsDisplay() {
    _showFps = !_showFps;
    auto* preferences = ax::UserDefault::getInstance();
    preferences->setBoolForKey("falkana.graphics.show_fps", _showFps);
    preferences->flush();
    refreshGraphicsMenu();
}

void AxmolGdLevelScene::cycleTextureFilter() {
    _textureFilterNearest = !_textureFilterNearest;
    for (auto* texture : _levelTextures) {
        if (!texture) continue;
        if (_textureFilterNearest) texture->setAliasTexParameters();
        else texture->setAntiAliasTexParameters();
    }
    auto* preferences = ax::UserDefault::getInstance();
    preferences->setIntegerForKey("falkana.graphics.texture_filter", _textureFilterNearest ? 1 : 0);
    preferences->flush();
    refreshGraphicsMenu();
}

void AxmolGdLevelScene::cycleFpsLimit() {
    switch (_fpsLimit) {
        case 30: _fpsLimit = 60; break;
        case 60: _fpsLimit = 90; break;
        case 90: _fpsLimit = 120; break;
        default: _fpsLimit = 30; break;
    }
    auto* preferences = ax::UserDefault::getInstance();
    preferences->setIntegerForKey("falkana.graphics.fps_limit", _fpsLimit);
    preferences->flush();
    refreshGraphicsMenu();
}

} // namespace falkana::engine