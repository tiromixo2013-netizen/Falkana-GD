#include "falkana_vk_bridge_api.h"
#include <shaderc/shaderc.h>

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <string>
#include <regex>

namespace {
std::string normalizeCocosGlsl(const char* source, std::size_t size, bool vertex) {
    std::string text(source, size);
    // Cocos 2.x commonly supplies GLSL ES 1.00. Vulkan GLSL requires a
    // desktop profile with explicit stage interfaces and a fragment output.
    text = std::regex_replace(text, std::regex(R"(^\s*#\s*version\s+100[^\n]*\n?)", std::regex::icase), "");
    text = std::regex_replace(text, std::regex(R"(^\s*precision\s+(lowp|mediump|highp)\s+\w+\s*;[^\n]*\n?)", std::regex::icase | std::regex::multiline), "");
    text = std::regex_replace(text, std::regex(R"(\b(lowp|mediump|highp)\b)"), "");
    text = std::regex_replace(text, std::regex(R"(\btexture2D\s*\()"), "texture(");
    text = std::regex_replace(text, std::regex(R"(\btextureCube\s*\()"), "texture(");
    // Geometry is already transformed to normalized device coordinates by
    // the Cocos capture layer. Cocos' standard MVP uniforms therefore become
    // identity constants; leaving them as ordinary GLSL uniforms would create
    // descriptors the current Vulkan pipeline layout cannot bind.
    text = std::regex_replace(text,
        std::regex(R"(\buniform\s+mat4\s+(CC_MVPMatrix|CC_PMatrix|CC_MVMatrix)\s*;)"),
        "const mat4 $1 = mat4(1.0);");
    // The current sprite descriptor layout exposes exactly one combined
    // image sampler at set 0 / binding 0. Unsupported uniforms/samplers are
    // rejected below rather than silently compiled into unbound descriptors.
    text = std::regex_replace(text,
        std::regex(R"((?:layout\s*\([^)]*\)\s*)?\buniform\s+sampler2D\s+(\w+)\s*;)"),
        "layout(set = 0, binding = 0) uniform sampler2D $1;");
    if (vertex) {
        // Match the Vulkan SpriteGpuVertex layout exactly: position at 0,
        // UV at 1, normalized color at 2. Do not rely on declaration order.
        text = std::regex_replace(text,
            std::regex(R"(\b(?:attribute|in)\s+(\w+)\s+a_position\s*;)"),
            "layout(location = 0) in $1 a_position;");
        text = std::regex_replace(text,
            std::regex(R"(\b(?:attribute|in)\s+(\w+)\s+a_texCoord\s*;)"),
            "layout(location = 1) in $1 a_texCoord;");
        text = std::regex_replace(text,
            std::regex(R"(\b(?:attribute|in)\s+(\w+)\s+a_color\s*;)"),
            "layout(location = 2) in $1 a_color;");
        text = std::regex_replace(text, std::regex(R"(\battribute\b)"), "in");
        text = std::regex_replace(text, std::regex(R"(\bvarying\b)"), "out");
    } else {
        text = std::regex_replace(text, std::regex(R"(\bvarying\b)"), "in");
        text = std::regex_replace(text, std::regex(R"(\bgl_FragColor\b)"), "falkanaFragColor");
        text.insert(0, "layout(location = 0) out vec4 falkanaFragColor;\n");
    }
    if (vertex) {
        std::string builtins;
        const char* names[] = {"CC_MVPMatrix", "CC_PMatrix", "CC_MVMatrix"};
        for (const char* name : names) {
            const std::regex identifier(std::string(R"(\b)") + name + R"(\b)");
            const std::regex declaration(std::string(R"(\b(?:uniform|const)\s+mat4\s+)") + name + R"(\b)");
            if (std::regex_search(text, identifier) && !std::regex_search(text, declaration)) {
                builtins += std::string("const mat4 ") + name + " = mat4(1.0);\n";
            }
        }
        text.insert(0, builtins);
    }
    text.insert(0, "#version 450\n");
    return text;
}
}

extern "C" __attribute__((visibility("default")))
int falkana_vk_backend_compile_glsl_to_spirv_v1(
    std::uint32_t stage, const char* source, std::size_t sourceSize,
    void* output, std::size_t outputCapacity, std::size_t* requiredSize,
    char* errorMessage, std::size_t errorCapacity) {
    if (requiredSize) *requiredSize = 0;
    if (errorMessage && errorCapacity) errorMessage[0] = '\0';
    if (!source || sourceSize == 0 || !requiredSize ||
        (stage != FALKANA_VK_SHADER_VERTEX_V1 &&
         stage != FALKANA_VK_SHADER_FRAGMENT_V1)) {
        if (errorMessage && errorCapacity)
            std::snprintf(errorMessage, errorCapacity, "invalid stage, source, or output-size pointer");
        return 0;
    }

    const std::string originalSource(source, sourceSize);
    const bool isVertex = stage == FALKANA_VK_SHADER_VERTEX_V1;
    // Ignore comments while inspecting declarations so documentation snippets
    // do not accidentally trip the supported-interface gate.
    const std::string commentFreeSource = std::regex_replace(originalSource,
        std::regex(R"(//[^\n]*|/\*[\s\S]*?\*/)"), "");
    const std::string inspectSource = std::regex_replace(commentFreeSource,
        std::regex(R"(\b(lowp|mediump|highp)\b)"), "");
    const std::regex samplerDecl(R"((?:layout\s*\([^)]*\)\s*)?\buniform\s+(sampler\w+)\s+(\w+)\s*;)");
    const auto samplerBegin = std::sregex_iterator(inspectSource.begin(), inspectSource.end(), samplerDecl);
    const auto samplerEnd = std::sregex_iterator();
    std::size_t samplerCount = 0;
    for (auto it = samplerBegin; it != samplerEnd; ++it) {
        ++samplerCount;
        const auto type = (*it)[1].str();
        if (isVertex || type != "sampler2D" || samplerCount > 1u) {
            if (errorMessage && errorCapacity)
                std::snprintf(errorMessage, errorCapacity,
                    "unsupported custom shader sampler interface: only one fragment sampler2D at set 0 binding 0 is supported");
            return 0;
        }
    }
    const std::regex supportedSamplerLayout(
        R"(layout\s*\(\s*set\s*=\s*0\s*,\s*binding\s*=\s*0\s*\)\s*uniform\s+sampler2D\s+\w+\s*;)");
    if (isVertex) {
        const std::regex attributeDecl(R"(\b(?:attribute|in)\s+\w+\s+(\w+)\s*;)");
        for (auto it = std::sregex_iterator(inspectSource.begin(), inspectSource.end(), attributeDecl);
             it != std::sregex_iterator(); ++it) {
            const auto name = (*it)[1].str();
            if (name != "a_position" && name != "a_texCoord" && name != "a_color") {
                if (errorMessage && errorCapacity)
                    std::snprintf(errorMessage, errorCapacity,
                        "unsupported custom vertex attribute: only a_position, a_texCoord and a_color match the Vulkan sprite vertex layout");
                return 0;
            }
        }
    }
    std::string checkedSource = std::regex_replace(inspectSource,
        std::regex(R"(\buniform\s+mat4\s+(CC_MVPMatrix|CC_PMatrix|CC_MVMatrix)\s*;)"), "");
    checkedSource = std::regex_replace(checkedSource,
        std::regex(R"((?:layout\s*\([^)]*\)\s*)?\buniform\s+sampler2D\s+\w+\s*;)"), "");
    if (std::regex_search(inspectSource, std::regex(R"(layout\s*\([^)]*\)\s*uniform\s+sampler2D)")) &&
        !std::regex_search(inspectSource, supportedSamplerLayout)) {
        if (errorMessage && errorCapacity)
            std::snprintf(errorMessage, errorCapacity,
                "unsupported custom shader descriptor: only set 0 binding 0 is available");
        return 0;
    }
    if (std::regex_search(checkedSource, std::regex(R"(\buniform\b)"))) {
        if (errorMessage && errorCapacity)
            std::snprintf(errorMessage, errorCapacity,
                "unsupported custom shader uniform: Cocos scalar/vector/matrix and extra descriptor uniforms are not yet bridged");
        return 0;
    }
    shaderc_compiler_t compiler = shaderc_compiler_initialize();
    if (!compiler) {
        if (errorMessage && errorCapacity)
            std::snprintf(errorMessage, errorCapacity, "shaderc compiler initialization failed");
        return 0;
    }
    shaderc_compile_options_t options = shaderc_compile_options_initialize();
    if (!options) {
        shaderc_compiler_release(compiler);
        if (errorMessage && errorCapacity)
            std::snprintf(errorMessage, errorCapacity, "shaderc options initialization failed");
        return 0;
    }

    shaderc_compile_options_set_source_language(options, shaderc_source_language_glsl);
    const std::string normalizedSource = normalizeCocosGlsl(source, sourceSize, isVertex);
    shaderc_compile_options_set_target_env(options, shaderc_target_env_vulkan,
                                           shaderc_env_version_vulkan_1_1);
    shaderc_compile_options_set_target_spirv(options, shaderc_spirv_version_1_3);
    // Cocos GLSL ES sources commonly omit explicit attribute/varying locations.
    // Let glslang assign deterministic SPIR-V locations for stage interfaces.
    shaderc_compile_options_set_auto_map_locations(options, true);
    shaderc_compile_options_set_optimization_level(options, shaderc_optimization_level_performance);

    const auto kind = stage == FALKANA_VK_SHADER_VERTEX_V1
        ? shaderc_vertex_shader : shaderc_fragment_shader;
    shaderc_compilation_result_t result = shaderc_compile_into_spv(
        compiler, normalizedSource.data(), normalizedSource.size(), kind, "falkana-runtime-shader", "main", options);

    int ok = 0;
    if (!result) {
        if (errorMessage && errorCapacity)
            std::snprintf(errorMessage, errorCapacity, "shaderc returned no compilation result");
    } else if (shaderc_result_get_compilation_status(result) != shaderc_compilation_status_success) {
        if (errorMessage && errorCapacity)
            std::snprintf(errorMessage, errorCapacity, "%s",
                shaderc_result_get_error_message(result));
    } else {
        const std::size_t bytes = shaderc_result_get_length(result);
        *requiredSize = bytes;
        if (!output || outputCapacity < bytes) {
            if (errorMessage && errorCapacity)
                std::snprintf(errorMessage, errorCapacity, "output buffer too small; query required_size first");
        } else {
            std::memcpy(output, shaderc_result_get_bytes(result), bytes);
            ok = 1;
        }
    }

    if (result) shaderc_result_release(result);
    shaderc_compile_options_release(options);
    shaderc_compiler_release(compiler);
    return ok;
}
