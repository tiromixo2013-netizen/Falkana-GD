#include "Gd22081ShaderTranslationBackend.h"

#include <GLSLANG/ShaderLang.h>
#include <angle_gl.h>

#include <mutex>
#include <string>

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

void configureGles2Resources(ShBuiltInResources& resources) {
    sh::InitBuiltInResources(&resources);
    resources.MaxVertexAttribs = 8;
    resources.MaxVertexUniformVectors = 128;
    resources.MaxVaryingVectors = 8;
    resources.MaxVertexTextureImageUnits = 0;
    resources.MaxCombinedTextureImageUnits = 8;
    resources.MaxTextureImageUnits = 8;
    resources.MaxFragmentUniformVectors = 16;
    resources.MaxDrawBuffers = 1;
    resources.MaxDualSourceDrawBuffers = 1;
    resources.OES_standard_derivatives = 0;
    resources.OES_EGL_image_external = 0;
}

} // namespace

GdSpirvModule AngleGlesToSpirvTranslator::translate(const GdShaderCompileInput& input) {
    std::lock_guard<std::mutex> lock(translatorMutex());
    GdSpirvModule result;

    if (input.source.empty()) {
        result.diagnostics = "GLSL ES source is empty";
        return result;
    }

    initializeAngle();
    ShBuiltInResources resources{};
    configureGles2Resources(resources);

    const sh::GLenum shaderType =
        input.stage == GdShaderStage::Vertex ? GL_VERTEX_SHADER : GL_FRAGMENT_SHADER;
    ShHandle compiler = sh::ConstructCompiler(
        shaderType, SH_GLES2_SPEC, SH_SPIRV_VULKAN_OUTPUT, &resources);
    if (compiler == nullptr) {
        result.diagnostics = "ANGLE could not create the requested GLES2 compiler";
        return result;
    }

    const std::string source(input.source);
    const char* sourceStrings[] = {source.c_str()};
    ShCompileOptions options{};
    options.objectCode = true;
    options.variables = true;
    options.emitSPIRV14 = true;
    options.initializeUninitializedLocals = true;
    options.removeInactiveVariables = true;

    result.success = sh::Compile(compiler, sourceStrings, 1, options);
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
