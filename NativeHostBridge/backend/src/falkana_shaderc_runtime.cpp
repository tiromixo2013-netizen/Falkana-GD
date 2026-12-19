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
    // The current sprite descriptor layout exposes exactly one combined
    // image sampler at set 0 / binding 0. Pin the conventional Cocos sampler
    // there instead of relying on implementation-specific implicit bindings.
    text = std::regex_replace(text,
        std::regex(R"(\buniform\s+sampler2D\s+(\w+)\s*;)"),
        "layout(set = 0, binding = 0) uniform sampler2D $1;");
    if (vertex) {
        text = std::regex_replace(text, std::regex(R"(\battribute\b)"), "in");
        text = std::regex_replace(text, std::regex(R"(\bvarying\b)"), "out");
    } else {
        text = std::regex_replace(text, std::regex(R"(\bvarying\b)"), "in");
        text = std::regex_replace(text, std::regex(R"(\bgl_FragColor\b)"), "falkanaFragColor");
        text.insert(0, "layout(location = 0) out vec4 falkanaFragColor;\n");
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
    const std::string normalizedSource = normalizeCocosGlsl(source, sourceSize,
        stage == FALKANA_VK_SHADER_VERTEX_V1);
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
