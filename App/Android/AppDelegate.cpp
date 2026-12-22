#include "AppDelegate.h"
#include "AxmolTextureCompressionProbe.h"
#include "AxmolVulkanCapabilityProbe.h"
#include "AxmolGdLevelScene.h"
#include "Gd22081EsslToSpirv.h"

#include "axmol/base/Data.h"
#include "axmol/rhi/Program.h"

#include <new>
#include <limits>
#include <string>

#include "axmol/audio/AudioEngine.h"


namespace
{
class FalkanaShaderProbeProgram final : public ax::Program
{
public:
    FalkanaShaderProbeProgram(ax::Data& vertex, ax::Data& fragment)
        : ax::Program(vertex, fragment)
    {
    }
};

bool runGd22081ShaderArchiveProbe()
{
    constexpr std::string_view vertexSource = R"(#version 310 es
precision highp float;
layout(location = 0) in vec4 a_position;
void main() { gl_Position = a_position; }
)";
    constexpr std::string_view fragmentSource = R"(#version 310 es
precision mediump float;
layout(location = 0) out vec4 fragColor;
void main() { fragColor = vec4(1.0); }
)";

    falkana::shader::CompiledEsslShader vertex;
    falkana::shader::CompiledEsslShader fragment;
    std::string diagnostics;
    if (!falkana::shader::compileEsslToSpirv(
            vertexSource, axslc::SC_STAGE_VERTEX, vertex, diagnostics))
    {
        AXLOGE("Falkana SPIR-V vertex probe compile failed: {}", diagnostics);
        return false;
    }
    if (!falkana::shader::compileEsslToSpirv(
            fragmentSource, axslc::SC_STAGE_FRAGMENT, fragment, diagnostics))
    {
        AXLOGE("Falkana SPIR-V fragment probe compile failed: {}", diagnostics);
        return false;
    }

    if (vertex.axslcArchive.empty() || fragment.axslcArchive.empty() ||
        vertex.axslcArchive.size() > static_cast<size_t>(std::numeric_limits<ssize_t>::max()) ||
        fragment.axslcArchive.size() > static_cast<size_t>(std::numeric_limits<ssize_t>::max()))
        return false;

    ax::Data vertexData;
    ax::Data fragmentData;
    if (vertexData.copy(vertex.axslcArchive.data(),
                        static_cast<ssize_t>(vertex.axslcArchive.size())) <= 0 ||
        fragmentData.copy(fragment.axslcArchive.data(),
                          static_cast<ssize_t>(fragment.axslcArchive.size())) <= 0)
        return false;

    auto* program = new (std::nothrow) FalkanaShaderProbeProgram(vertexData, fragmentData);
    if (!program)
        return false;
    const bool valid = program->isValid();
    if (!valid)
        AXLOGE("Falkana Axmol Program rejected the generated SPIR-V AXSLC pair.");
    delete program;
    return valid;
}
}  // namespace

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

    const bool shaderArchiveReady = runGd22081ShaderArchiveProbe();
    AXLOGI("Falkana SPIR-V -> AXSLC -> Axmol Program probe: {}",
           shaderArchiveReady ? "PASS" : "FAIL");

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
