#include "AppDelegate.h"
#include "Gd22AxmolRuntime.h"
#include "AxmolTextureCompressionProbe.h"
#include "AxmolVulkanCapabilityProbe.h"
#include "AxmolGdLevelLoader.h"
#include "AxmolGdLevelScene.h"

#include <string>

namespace
{
class FalkanaBootScene final : public ax::Scene
{
public:
    bool init() override
    {
        if (!ax::Scene::init())
            return false;

        const auto visible = ax::Director::getInstance()->getVisibleSize();
        const auto origin = ax::Director::getInstance()->getVisibleOrigin();
        const auto center = ax::Vec2(origin.x + visible.width * 0.5f,
                                     origin.y + visible.height * 0.5f);

        auto title = ax::Label::createWithSystemFont("Geometry Dash", "sans-serif", 34.0f);
        const auto level = falkana::engine::AxmolGdLevelLoader::loadBuiltIn(1);
        std::string statusText;
        if (level) {
            statusText = "Original Level 1 loaded: " +
                std::to_string(level.document.objects.size()) + " objects\n" +
                "Gameplay rendering and physics migration is ongoing";
        } else {
            statusText = "Original level data not packaged\n" + level.error;
        }
        auto status = ax::Label::createWithSystemFont(statusText, "sans-serif", 16.0f);
        if (!title || !status)
            return false;

        title->setPosition(center + ax::Vec2(0.0f, 34.0f));
        status->setPosition(center + ax::Vec2(0.0f, -28.0f));
        addChild(title);
        addChild(status);

        auto* runtime = falkana::engine::Gd22AxmolRuntime::create();
        if (!runtime)
            return false;
        addChild(runtime);
        return true;
    }

    CREATE_FUNC(FalkanaBootScene);
};
}

void FalkanaAppDelegate::applicationWillLaunch()
{
    ax::GraphicsCore::setVulkanMinAndroidApiLevel(24);
}

bool FalkanaAppDelegate::applicationDidFinishLaunching()
{
    auto director = ax::Director::getInstance();
    auto renderView = director->getRenderView();

    if (!renderView)
    {
        renderView = ax::RenderView::create("Geometry Dash");
        if (!renderView)
            return false;
        director->setRenderView(renderView);
    }

    falkana::engine::AxmolVulkanCapabilityProbe::logActiveDevice();

    director->setAnimationInterval(1.0 / 60.0);
    renderView->setDesignResolutionSize(480, 320, ax::ResolutionPolicy::SHOW_ALL);

    const auto textureStatus = falkana::engine::AxmolTextureCompressionProbe::query();
    AXLOGI("Geometry Dash texture format: {}",
           falkana::engine::AxmolTextureCompressionProbe::formatName(textureStatus.selected.format));
    director->runWithScene(falkana::engine::AxmolGdLevelScene::create());
    return true;
}

void FalkanaAppDelegate::applicationDidEnterBackground()
{
    ax::Director::getInstance()->deactivate();
}

void FalkanaAppDelegate::applicationWillEnterForeground()
{
    ax::Director::getInstance()->activate();
}

void FalkanaAppDelegate::applicationWillQuit()
{
}
