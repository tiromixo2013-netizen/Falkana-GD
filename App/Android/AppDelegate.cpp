#include "AppDelegate.h"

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

        auto title = ax::Label::createWithSystemFont("Falkana Engine", "sans-serif", 34.0f);
        if (!title)
            return false;

        title->setPosition(ax::Vec2(origin.x + visible.width * 0.5f,\n                                    origin.y + visible.height * 0.5f));
        addChild(title);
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
        renderView = ax::RenderView::create("Falkana");
        if (!renderView)
            return false;
        director->setRenderView(renderView);
    }

    director->setAnimationInterval(1.0 / 60.0);
    renderView->setDesignResolutionSize(1280, 720, ax::ResolutionPolicy::SHOW_ALL);
    director->runWithScene(FalkanaBootScene::create());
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
