#include "AppDelegate.h"
#include "Gd22081VulkanBindingCapture.h"
#include "Gd22081VulkanResourceStore.h"
#include "axmol/2d/Menu.h"
#include "AxmolTextureCompressionProbe.h"
#include "AxmolVulkanCapabilityProbe.h"
#include "AxmolGdLevelLoader.h"
#include "AxmolGdLevelScene.h"
#include "AxmolGdSandboxScene.h"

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
        const auto center = origin + ax::Vec2(visible.width * 0.5f, visible.height * 0.5f);

        auto title = ax::Label::createWithSystemFont("Geometry Dash", "sans-serif", 30.0f);
        const auto level = falkana::engine::AxmolGdLevelLoader::loadBuiltIn(1);
        const std::string statusText = level
            ? "Original Level 1 data: " + std::to_string(level.document.objects.size()) + " objects"
            : "Original Level 1 unavailable: " + level.error;
        auto status = ax::Label::createWithSystemFont(statusText, "sans-serif", 13.0f);
        auto original = ax::MenuItemFont::create("Original Level 1", [](ax::Object*) {
            ax::Director::getInstance()->replaceScene(
                falkana::engine::AxmolGdLevelScene::create());
        });
        auto sandbox = ax::MenuItemFont::create("Sandbox Tests", [](ax::Object*) {
            ax::Director::getInstance()->replaceScene(
                falkana::engine::AxmolGdSandboxScene::create());
        });
        auto menu = ax::Menu::create(original, sandbox, nullptr);
        if (!title || !status || !original || !sandbox || !menu)
            return false;

        title->setPosition(center + ax::Vec2(0.0f, 82.0f));
        status->setPosition(center + ax::Vec2(0.0f, 38.0f));
        menu->alignItemsVerticallyWithPadding(16.0f);
        menu->setPosition(center + ax::Vec2(0.0f, -42.0f));
        addChild(title);
        addChild(status);
        addChild(menu);
        return true;
    }

    CREATE_FUNC(FalkanaBootScene);
};
}

void FalkanaAppDelegate::applicationWillLaunch()
{
    // Register before GraphicsCore initializes so Axmol publishes its
    // engine-owned Vulkan device/queue handles to the compatibility layer.
    ax::GraphicsCore::setVulkanInterop(&falkana::engine::Gd22081VulkanBindingCapture::instance());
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

    ax::rhi::VulkanBinding binding{};
    if (falkana::engine::Gd22081VulkanBindingCapture::instance().getBinding(binding))
    {
        AXLOGI("Falkana Vulkan interop: shared device and graphics queue captured");
    }
    else
    {
        AXLOGE("Falkana Vulkan interop: Axmol Vulkan binding was not published");
        return false;
    }

    falkana::engine::AxmolVulkanCapabilityProbe::logActiveDevice();

    // Real RHI smoke test: allocate/update/release a Vulkan buffer and image.
    // This validates the engine-owned resource path, not original GD loading.
    falkana::engine::Gd22081VulkanResourceStore resourceSmokeTest;
    if (resourceSmokeTest.runSmokeTest())
        AXLOGI("Falkana Vulkan resources: buffer + texture allocation/upload/release PASS");
    else
        AXLOGE("Falkana Vulkan resources: buffer/texture smoke test FAILED");
    director->setAnimationInterval(1.0 / 60.0);
    renderView->setDesignResolutionSize(480, 320, ax::ResolutionPolicy::SHOW_ALL);

    const auto textureStatus = falkana::engine::AxmolTextureCompressionProbe::query();
    AXLOGI("Geometry Dash texture format: {}",
           falkana::engine::AxmolTextureCompressionProbe::formatName(textureStatus.selected.format));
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
