#pragma once

// Geometry Dash 2.2081 ARM64: exact undefined GLES imports observed in
// libcocos2dcpp.so. This is an import-coverage manifest, NOT an implementation
// of GLES and NOT evidence that these calls have been redirected to Vulkan.
//
// Keep the binary-facing GLES names/types stable at the loader boundary while
// the implementation behind the boundary records state and emits Vulkan work.

#include <array>
#include <cstddef>
#include <string_view>

namespace falkana::gd22081 {

enum class GlesImportGroup : unsigned char {
    Buffer,
    Texture,
    ShaderProgram,
    VertexInput,
    Draw,
    Framebuffer,
    RasterState,
    Uniform,
    QueryReadback
};

struct GlesImport {
    std::string_view name;
    GlesImportGroup group;
};

inline constexpr std::array<GlesImport, 84> kGd22081GlesImports{{
    {"glActiveTexture", GlesImportGroup::Texture},
    {"glAttachShader", GlesImportGroup::ShaderProgram},
    {"glBindAttribLocation", GlesImportGroup::VertexInput},
    {"glBindBuffer", GlesImportGroup::Buffer},
    {"glBindFramebuffer", GlesImportGroup::Framebuffer},
    {"glBindRenderbuffer", GlesImportGroup::Framebuffer},
    {"glBindTexture", GlesImportGroup::Texture},
    {"glBlendEquation", GlesImportGroup::RasterState},
    {"glBlendFunc", GlesImportGroup::RasterState},
    {"glBufferData", GlesImportGroup::Buffer},
    {"glBufferSubData", GlesImportGroup::Buffer},
    {"glCheckFramebufferStatus", GlesImportGroup::Framebuffer},
    {"glClear", GlesImportGroup::RasterState},
    {"glClearColor", GlesImportGroup::RasterState},
    {"glClearDepthf", GlesImportGroup::RasterState},
    {"glClearStencil", GlesImportGroup::RasterState},
    {"glCompileShader", GlesImportGroup::ShaderProgram},
    {"glCompressedTexImage2D", GlesImportGroup::Texture},
    {"glCreateProgram", GlesImportGroup::ShaderProgram},
    {"glCreateShader", GlesImportGroup::ShaderProgram},
    {"glDeleteBuffers", GlesImportGroup::Buffer},
    {"glDeleteFramebuffers", GlesImportGroup::Framebuffer},
    {"glDeleteProgram", GlesImportGroup::ShaderProgram},
    {"glDeleteRenderbuffers", GlesImportGroup::Framebuffer},
    {"glDeleteShader", GlesImportGroup::ShaderProgram},
    {"glDeleteTextures", GlesImportGroup::Texture},
    {"glDepthFunc", GlesImportGroup::RasterState},
    {"glDepthMask", GlesImportGroup::RasterState},
    {"glDisable", GlesImportGroup::RasterState},
    {"glDisableVertexAttribArray", GlesImportGroup::VertexInput},
    {"glDrawArrays", GlesImportGroup::Draw},
    {"glDrawElements", GlesImportGroup::Draw},
    {"glEnable", GlesImportGroup::RasterState},
    {"glEnableVertexAttribArray", GlesImportGroup::VertexInput},
    {"glFramebufferRenderbuffer", GlesImportGroup::Framebuffer},
    {"glFramebufferTexture2D", GlesImportGroup::Framebuffer},
    {"glGenBuffers", GlesImportGroup::Buffer},
    {"glGenFramebuffers", GlesImportGroup::Framebuffer},
    {"glGenRenderbuffers", GlesImportGroup::Framebuffer},
    {"glGenTextures", GlesImportGroup::Texture},
    {"glGenerateMipmap", GlesImportGroup::Texture},
    {"glGetBooleanv", GlesImportGroup::QueryReadback},
    {"glGetError", GlesImportGroup::QueryReadback},
    {"glGetFloatv", GlesImportGroup::QueryReadback},
    {"glGetIntegerv", GlesImportGroup::QueryReadback},
    {"glGetProgramInfoLog", GlesImportGroup::ShaderProgram},
    {"glGetProgramiv", GlesImportGroup::ShaderProgram},
    {"glGetShaderInfoLog", GlesImportGroup::ShaderProgram},
    {"glGetShaderSource", GlesImportGroup::ShaderProgram},
    {"glGetShaderiv", GlesImportGroup::ShaderProgram},
    {"glGetString", GlesImportGroup::QueryReadback},
    {"glGetUniformLocation", GlesImportGroup::Uniform},
    {"glIsEnabled", GlesImportGroup::QueryReadback},
    {"glLineWidth", GlesImportGroup::RasterState},
    {"glLinkProgram", GlesImportGroup::ShaderProgram},
    {"glPixelStorei", GlesImportGroup::Texture},
    {"glReadPixels", GlesImportGroup::QueryReadback},
    {"glRenderbufferStorage", GlesImportGroup::Framebuffer},
    {"glScissor", GlesImportGroup::RasterState},
    {"glShaderSource", GlesImportGroup::ShaderProgram},
    {"glStencilFunc", GlesImportGroup::RasterState},
    {"glStencilMask", GlesImportGroup::RasterState},
    {"glStencilOp", GlesImportGroup::RasterState},
    {"glTexImage2D", GlesImportGroup::Texture},
    {"glTexParameteri", GlesImportGroup::Texture},
    {"glUniform1f", GlesImportGroup::Uniform},
    {"glUniform1i", GlesImportGroup::Uniform},
    {"glUniform2f", GlesImportGroup::Uniform},
    {"glUniform2fv", GlesImportGroup::Uniform},
    {"glUniform2i", GlesImportGroup::Uniform},
    {"glUniform2iv", GlesImportGroup::Uniform},
    {"glUniform3f", GlesImportGroup::Uniform},
    {"glUniform3fv", GlesImportGroup::Uniform},
    {"glUniform3i", GlesImportGroup::Uniform},
    {"glUniform3iv", GlesImportGroup::Uniform},
    {"glUniform4f", GlesImportGroup::Uniform},
    {"glUniform4fv", GlesImportGroup::Uniform},
    {"glUniform4i", GlesImportGroup::Uniform},
    {"glUniform4iv", GlesImportGroup::Uniform},
    {"glUniformMatrix3fv", GlesImportGroup::Uniform},
    {"glUniformMatrix4fv", GlesImportGroup::Uniform},
    {"glUseProgram", GlesImportGroup::ShaderProgram},
    {"glVertexAttribPointer", GlesImportGroup::VertexInput},
    {"glViewport", GlesImportGroup::RasterState},
}};

static_assert(kGd22081GlesImports.size() == 84);

// Manifest-driven lookup is shared by symbol resolution, diagnostics and tests.
// It deliberately describes imports only; it does not claim that a symbol is
// exported or that its Vulkan implementation exists.
constexpr const GlesImport* findGlesImport(std::string_view name) noexcept {
    for (const auto& entry : kGd22081GlesImports)
        if (entry.name == name)
            return &entry;
    return nullptr;
}

constexpr std::size_t countGlesImports(GlesImportGroup group) noexcept {
    std::size_t count = 0;
    for (const auto& entry : kGd22081GlesImports)
        if (entry.group == group)
            ++count;
    return count;
}

constexpr bool hasUniqueGlesImportNames() noexcept {
    for (std::size_t i = 0; i < kGd22081GlesImports.size(); ++i)
        for (std::size_t j = i + 1; j < kGd22081GlesImports.size(); ++j)
            if (kGd22081GlesImports[i].name == kGd22081GlesImports[j].name)
                return false;
    return true;
}
static_assert(hasUniqueGlesImportNames(), "Duplicate GLES import in manifest");

} // namespace falkana::gd22081
