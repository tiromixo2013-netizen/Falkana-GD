#include "AppDelegate.h"
#include "AxmolTextureCompressionProbe.h"
#include "AxmolVulkanCapabilityProbe.h"
#include "AxmolGdLevelScene.h"

#include "axmol/audio/AudioEngine.h"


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

    falkana::engine::AxmolVulkanCapabilityProbe::logActiveDevice();

    director->setAnimationInterval(1.0 / 60.0);
    renderView->setDesignResolutionSize(480, 320, ax::ResolutionPolicy::SHOW_ALL);

    const auto textureStatus = falkana::engine::AxmolTextureCompressionProbe::query();
    AXLOGI("Falkana texture format: {}",
           falkana::engine::AxmolTextureCompressionProbe::formatName(textureStatus.selected.format));
    director->runWithScene(falkana::engine::AxmolGdLevelScene::create());
    return true;
}

void FalkanaAppDelegate::applicationDidEnterBackground()
{
    ax::AudioEngine::pauseAll();
    ax::Director::getInstance()->deactivate();
}

void FalkanaAppDelegate::applicationWillEnterForeground()
{
    ax::Director::getInstance()->activate();
    ax::AudioEngine::resumeAll();
}

void FalkanaAppDelegate::applicationWillQuit()
{
}
