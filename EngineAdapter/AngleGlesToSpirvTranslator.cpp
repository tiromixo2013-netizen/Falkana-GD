#include "Gd22081ShaderTranslationBackend.h"

#include <GLSLANG/ShaderLang.h>
#include <angle_gl.h>

#include <algorithm>
#include <mutex>
#include <string>
#include <vector>

namespace falkana::gd22081 {
namespace {

std::mutex& translatorMutex() {
    static std::mutex mutex;
    return mutex;
}

void initializeAngle() {
    static const bool initialized = [] {
        sh::Initialize();
        return true;
    }();
    (void)initialized;
}

void configureGles2Resources(ShBuiltInResources& resources,
                             const GdGles2ResourceLimits& limits) {
    sh::InitBuiltInResources(&resources);
    resources.MaxVertexAttribs = limits.maxVertexAttribs;
    resources.MaxVertexUniformVectors = limits.maxVertexUniformVectors;
    resources.MaxVaryingVectors = limits.maxVaryingVectors;
    resources.MaxVertexTextureImageUnits = limits.maxVertexTextureImageUnits;
    resources.MaxCombinedTextureImageUnits = limits.maxCombinedTextureImageUnits;
    resources.MaxTextureImageUnits = limits.maxTextureImageUnits;
    resources.MaxFragmentUniformVectors = limits.maxFragmentUniformVectors;
    resources.MaxDrawBuffers = limits.maxDrawBuffers;
    resources.MaxDualSourceDrawBuffers = limits.maxDualSourceDrawBuffers;
    resources.OES_standard_derivatives = limits.oesStandardDerivatives ? 1 : 0;
    resources.OES_EGL_image_external = limits.oesEglImageExternal ? 1 : 0;
}

} // namespace

AngleGlesToSpirvTranslator::AngleGlesToSpirvTranslator(GdGles2ResourceLimits limits)
    : limits_(limits) {}

GdSpirvModule AngleGlesToSpirvTranslator::translate(const GdShaderCompileInput& input) {
    std::lock_guard<std::mutex> lock(translatorMutex());
    GdSpirvModule result;

    if (input.sourceFragments.empty() || input.sourceFragments.size() > 64) {
        result.diagnostics = "GLSL ES source fragment count must be between 1 and 64";
        return result;
    }

    std::vector<std::string> ownedSources;
    std::vector<const char*> sourcePointers;
    ownedSources.reserve(input.sourceFragments.size());
    sourcePointers.reserve(input.sourceFragments.size());

    std::size_t totalBytes = 0;
    for (const std::string_view fragment : input.sourceFragments) {
        if (fragment.find('\0') != std::string_view::npos) {
            result.diagnostics = "GLSL ES source fragment contains an embedded NUL byte";
            return result;
        }
        totalBytes += fragment.size();
        if (totalBytes > 4u * 1024u * 1024u) {
            result.diagnostics = "GLSL ES source exceeds the 4 MiB translator input limit";
            return result;
        }
        ownedSources.emplace_back(fragment);
    }
    for (const std::string& source : ownedSources) {
        sourcePointers.push_back(source.c_str());
    }

    initializeAngle();
    ShBuiltInResources resources{};
    configureGles2Resources(resources, limits_);

    const sh::GLenum shaderType =
        input.stage == GdShaderStage::Vertex ? GL_VERTEX_SHADER : GL_FRAGMENT_SHADER;
    ShHandle compiler = sh::ConstructCompiler(
        shaderType, SH_GLES2_SPEC, SH_SPIRV_VULKAN_OUTPUT, &resources);
    if (compiler == nullptr) {
        result.diagnostics = "ANGLE could not create the requested GLES2 compiler";
        return result;
    }

    ShCompileOptions options{};
    options.objectCode = true;
    options.variables = true;
    options.emitSPIRV14 = true;
    options.initializeUninitializedLocals = true;
    options.removeInactiveVariables = true;

    result.success = sh::Compile(compiler, sourcePointers.data(), sourcePointers.size(), options);
    result.diagnostics = sh::GetInfoLog(compiler);

    if (result.success) {
        const sh::BinaryBlob& blob = sh::GetObjectBinaryBlob(compiler);
        result.words.assign(blob.begin(), blob.end());
        if (result.words.size() < 5 || result.words.front() != 0x07230203u) {
            result.success = false;
            result.words.clear();
            result.diagnostics += "\nANGLE returned an invalid SPIR-V module header";
        }
    }

    sh::Destruct(compiler);
    return result;
}

} // namespace falkana::gd22081
