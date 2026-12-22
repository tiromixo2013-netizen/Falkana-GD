#include "Gd22081GlesAbiBridge.h"
#include "Gd22081EsslToSpirv.h"
#include <axmol/rhi/axslc-spec.h>

#include <cstdint>
#include <limits>
#include <cstring>
#include <algorithm>
#include <string>
#include <utility>

namespace falkana::engine {

Gd22081GlesAbiBridge::Gd22081GlesAbiBridge()
    : buffers_(commands_, names_),
      textures_(commands_, names_),
      vertexInput_(commands_, names_),
      shaderPrograms_([](falkana::gd22081::GlesShaderStage stage, std::string_view source) {
          falkana::shader::CompiledEsslShader compiled;
          std::string diagnostics;
          const auto stageFourCC = stage == falkana::gd22081::GlesShaderStage::Vertex
              ? SC_STAGE_VERTEX : SC_STAGE_FRAGMENT;
          const bool success = falkana::shader::compileEsslToSpirv(
              source, stageFourCC, compiled, diagnostics);
          return falkana::gd22081::GlesCompileResult{success, std::move(diagnostics)};
      }),
      executor_(resources_) {}

Gd22081GlesAbiBridge& Gd22081GlesAbiBridge::instance() {
    static Gd22081GlesAbiBridge bridge;
    return bridge;
}

bool Gd22081GlesAbiBridge::scheduleFrame(ax::Renderer& renderer) {
    return Gd22081GraphicsBridgeRenderHook::scheduleFrame(renderer, commands_, executor_);
}

void Gd22081GlesAbiBridge::setError(std::uint32_t error) noexcept {
    std::uint32_t expected = 0;
    (void)error_.compare_exchange_strong(expected, error, std::memory_order_relaxed);
}

std::uint32_t Gd22081GlesAbiBridge::getError() noexcept {
    const auto own = error_.exchange(0, std::memory_order_relaxed);
    if (own) return own;
    if (const auto e = buffers_.getError()) return e;
    if (const auto e = textures_.getError()) return e;
    return vertexInput_.getError();
}

} // namespace falkana::engine

namespace {
using Bridge = falkana::engine::Gd22081GlesAbiBridge;
constexpr unsigned int GL_ARRAY_BUFFER_BINDING_VALUE = 0x8894;
constexpr unsigned int GL_ELEMENT_ARRAY_BUFFER_BINDING_VALUE = 0x8895;
constexpr unsigned int GL_TEXTURE_BINDING_2D_VALUE = 0x8069;
constexpr unsigned int GL_ACTIVE_TEXTURE_VALUE = 0x84E0;
constexpr unsigned int GL_MAX_VERTEX_ATTRIBS_VALUE = 0x8869;
constexpr unsigned int GL_MAX_TEXTURE_IMAGE_UNITS_VALUE = 0x8872;
constexpr unsigned int GL_VENDOR_VALUE = 0x1F00;
constexpr unsigned int GL_RENDERER_VALUE = 0x1F01;
constexpr unsigned int GL_VERSION_VALUE = 0x1F02;
constexpr unsigned int GL_EXTENSIONS_VALUE = 0x1F03;
constexpr unsigned int GL_VERTEX_SHADER_VALUE = 0x8B31;
constexpr unsigned int GL_FRAGMENT_SHADER_VALUE = 0x8B30;
constexpr unsigned int GL_SHADER_TYPE_VALUE = 0x8B4F;
constexpr unsigned int GL_DELETE_STATUS_VALUE = 0x8B80;
constexpr unsigned int GL_COMPILE_STATUS_VALUE = 0x8B81;
constexpr unsigned int GL_LINK_STATUS_VALUE = 0x8B82;
constexpr unsigned int GL_INFO_LOG_LENGTH_VALUE = 0x8B84;
constexpr unsigned int GL_ATTACHED_SHADERS_VALUE = 0x8B85;
constexpr unsigned int GL_SHADER_SOURCE_LENGTH_VALUE = 0x8B88;
const unsigned char kVendor[] = "Falkana";
const unsigned char kRenderer[] = "Axmol Vulkan 1.1";
const unsigned char kVersion[] = "OpenGL ES 2.0 compatibility ABI (Vulkan translation)";
const unsigned char kExtensions[] = "";

template <typename Fn> void guarded(Fn&& fn) noexcept {
    try { fn(); } catch (...) { Bridge::instance().setError(0x0505); }
}
template <typename T, typename Fn> T guardedValue(T fallback, Fn&& fn) noexcept {
    try { return fn(); } catch (...) { Bridge::instance().setError(0x0505); return fallback; }
}

void copyTextResult(const std::string& value, int bufSize, int* length, char* output) {
    if (bufSize < 0 || (bufSize > 0 && !output)) { Bridge::instance().setError(0x0501); return; }
    const auto written = bufSize > 0 ? std::min<std::size_t>(value.size(), static_cast<std::size_t>(bufSize - 1)) : 0u;
    if (bufSize > 0) { if (written) std::memcpy(output, value.data(), written); output[written] = '\0'; }
    if (length) *length = static_cast<int>(written);
}

bool validOutput(int count, const void* output) {
    if (count < 0 || (count > 0 && !output)) {
        Bridge::instance().setError(0x0501);
        return false;
    }
    return true;
}
}

extern "C" {

void glGenBuffers(int count, unsigned int* buffers) {
    guarded([&] { if (validOutput(count, buffers)) Bridge::instance().buffers().genBuffers(count, buffers); });
}
void glDeleteBuffers(int count, const unsigned int* buffers) {
    guarded([&] { if (validOutput(count, buffers)) Bridge::instance().buffers().deleteBuffers(count, buffers); });
}
void glBindBuffer(unsigned int target, unsigned int buffer) {
    guarded([&] { Bridge::instance().buffers().bindBuffer(target, buffer); });
}
void glBufferData(unsigned int target, std::intptr_t size, const void* data, unsigned int usage) {
    guarded([&] { Bridge::instance().buffers().bufferData(target, size, data, usage); });
}
void glBufferSubData(unsigned int target, std::intptr_t offset, std::intptr_t size, const void* data) {
    guarded([&] { Bridge::instance().buffers().bufferSubData(target, offset, size, data); });
}
void glGenTextures(int count, unsigned int* textures) {
    guarded([&] { if (validOutput(count, textures)) Bridge::instance().textures().genTextures(count, textures); });
}
void glDeleteTextures(int count, const unsigned int* textures) {
    guarded([&] { if (validOutput(count, textures)) Bridge::instance().textures().deleteTextures(count, textures); });
}
void glActiveTexture(unsigned int texture) { guarded([&] { Bridge::instance().textures().activeTexture(texture); }); }
void glBindTexture(unsigned int target, unsigned int texture) { guarded([&] { Bridge::instance().textures().bindTexture(target, texture); }); }
void glTexParameteri(unsigned int target, unsigned int pname, int param) {
    guarded([&] { Bridge::instance().textures().texParameteri(target, pname, param); });
}
void glTexImage2D(unsigned int target, int level, int internalFormat, int width, int height,
                  int border, unsigned int format, unsigned int type, const void* pixels) {
    guarded([&] { Bridge::instance().textures().texImage2D(target, level, internalFormat, width, height,
                                              border, format, type, pixels); });
}
void glVertexAttribPointer(unsigned int index, int size, unsigned int type,
                           unsigned char normalized, int stride, const void* pointer) {
    guarded([&] {
        auto& b = Bridge::instance();
        const auto offset = reinterpret_cast<std::uintptr_t>(pointer);
        b.vertexInput().vertexAttribPointer(index, size, type, normalized != 0, stride,
            b.buffers().boundArrayBuffer(), static_cast<std::size_t>(offset));
    });
}
void glEnableVertexAttribArray(unsigned int index) { guarded([&] { Bridge::instance().vertexInput().enableVertexAttribArray(index); }); }
void glDisableVertexAttribArray(unsigned int index) { guarded([&] { Bridge::instance().vertexInput().disableVertexAttribArray(index); }); }
unsigned int glGetError(void) { return Bridge::instance().getError(); }

void glGetIntegerv(unsigned int pname, int* data) {
    if (!data) { Bridge::instance().setError(0x0501); return; }
    auto& b = Bridge::instance();
    switch (pname) {
    case GL_ARRAY_BUFFER_BINDING_VALUE: *data = static_cast<int>(b.buffers().boundArrayBuffer()); break;
    case GL_ELEMENT_ARRAY_BUFFER_BINDING_VALUE: *data = static_cast<int>(b.buffers().boundElementBuffer()); break;
    case GL_TEXTURE_BINDING_2D_VALUE: *data = static_cast<int>(b.textures().boundTexture2D()); break;
    case GL_ACTIVE_TEXTURE_VALUE: *data = static_cast<int>(0x84C0u + b.textures().activeTextureUnit()); break;
    case GL_MAX_VERTEX_ATTRIBS_VALUE: *data = static_cast<int>(b.vertexInput().maxAttributes()); break;
    case GL_MAX_TEXTURE_IMAGE_UNITS_VALUE: *data = static_cast<int>(falkana::gd22081::Gd22081GlesTextureTranslator::MinimumTextureUnits); break;
    default: b.setError(0x0500); break;
    }
}
const unsigned char* glGetString(unsigned int name) {
    switch (name) {
    case GL_VENDOR_VALUE: return kVendor;
    case GL_RENDERER_VALUE: return kRenderer;
    case GL_VERSION_VALUE: return kVersion;
    case GL_EXTENSIONS_VALUE: return kExtensions;
    default: Bridge::instance().setError(0x0500); return nullptr;
    }
}



unsigned int glCreateShader(unsigned int type) {
    return guardedValue(0u, [&] {
        if (type != GL_VERTEX_SHADER_VALUE && type != GL_FRAGMENT_SHADER_VALUE) {
            Bridge::instance().setError(0x0500); return 0u;
        }
        return Bridge::instance().shaderPrograms().createShader(
            type == GL_VERTEX_SHADER_VALUE ? falkana::gd22081::GlesShaderStage::Vertex
                                           : falkana::gd22081::GlesShaderStage::Fragment);
    });
}
void glDeleteShader(unsigned int shader) {
    guarded([&] { if (!Bridge::instance().shaderPrograms().deleteShader(shader)) Bridge::instance().setError(0x0501); });
}
void glShaderSource(unsigned int shader, int count, const char* const* strings, const int* lengths) {
    guarded([&] { if (!Bridge::instance().shaderPrograms().shaderSource(shader, count, strings, lengths)) Bridge::instance().setError(0x0501); });
}
void glCompileShader(unsigned int shader) {
    guarded([&] { if (!Bridge::instance().shaderPrograms().compileShader(shader)) Bridge::instance().setError(0x0501); });
}
void glGetShaderiv(unsigned int shader, unsigned int pname, int* params) {
    guarded([&] {
        if (!params) { Bridge::instance().setError(0x0501); return; }
        auto& state = Bridge::instance().shaderPrograms();
        falkana::gd22081::GlesShaderStage stage{};
        if (!state.shaderStage(shader, stage)) { Bridge::instance().setError(0x0501); return; }
        switch (pname) {
        case GL_SHADER_TYPE_VALUE: *params = stage == falkana::gd22081::GlesShaderStage::Vertex ? GL_VERTEX_SHADER_VALUE : GL_FRAGMENT_SHADER_VALUE; break;
        case GL_COMPILE_STATUS_VALUE: *params = state.shaderCompileStatus(shader) ? 1 : 0; break;
        case GL_DELETE_STATUS_VALUE: *params = state.shaderDeleteStatus(shader) ? 1 : 0; break;
        case GL_INFO_LOG_LENGTH_VALUE: *params = static_cast<int>(state.shaderInfoLog(shader).size() + 1); break;
        case GL_SHADER_SOURCE_LENGTH_VALUE: *params = static_cast<int>(state.shaderSourceText(shader).size() + 1); break;
        default: Bridge::instance().setError(0x0500); break;
        }
    });
}
void glGetShaderInfoLog(unsigned int shader, int bufSize, int* length, char* infoLog) {
    guarded([&] { copyTextResult(Bridge::instance().shaderPrograms().shaderInfoLog(shader), bufSize, length, infoLog); });
}
void glGetShaderSource(unsigned int shader, int bufSize, int* length, char* source) {
    guarded([&] { copyTextResult(Bridge::instance().shaderPrograms().shaderSourceText(shader), bufSize, length, source); });
}
unsigned int glCreateProgram(void) { return guardedValue(0u, [] { return Bridge::instance().shaderPrograms().createProgram(); }); }
void glDeleteProgram(unsigned int program) {
    guarded([&] { if (!Bridge::instance().shaderPrograms().deleteProgram(program)) Bridge::instance().setError(0x0501); });
}
void glAttachShader(unsigned int program, unsigned int shader) {
    guarded([&] { if (!Bridge::instance().shaderPrograms().attachShader(program, shader)) Bridge::instance().setError(0x0502); });
}
void glDetachShader(unsigned int program, unsigned int shader) {
    guarded([&] { if (!Bridge::instance().shaderPrograms().detachShader(program, shader)) Bridge::instance().setError(0x0502); });
}
void glBindAttribLocation(unsigned int program, unsigned int index, const char* name) {
    if (!name) { Bridge::instance().setError(0x0501); return; }
    guarded([&] { if (!Bridge::instance().shaderPrograms().bindAttributeLocation(program, index, name)) Bridge::instance().setError(0x0502); });
}
void glLinkProgram(unsigned int program) {
    guarded([&] { if (!Bridge::instance().shaderPrograms().linkProgram(program)) Bridge::instance().setError(0x0501); });
}
void glUseProgram(unsigned int program) {
    guarded([&] { if (!Bridge::instance().shaderPrograms().useProgram(program)) Bridge::instance().setError(0x0502); });
}
void glGetProgramiv(unsigned int program, unsigned int pname, int* params) {
    guarded([&] {
        if (!params) { Bridge::instance().setError(0x0501); return; }
        auto& state = Bridge::instance().shaderPrograms();
        switch (pname) {
        case GL_LINK_STATUS_VALUE: *params = state.programLinkStatus(program) ? 1 : 0; break;
        case GL_DELETE_STATUS_VALUE: *params = state.programDeleteStatus(program) ? 1 : 0; break;
        case GL_INFO_LOG_LENGTH_VALUE: *params = static_cast<int>(state.programInfoLog(program).size() + 1); break;
        case GL_ATTACHED_SHADERS_VALUE: *params = static_cast<int>(state.attachedShaders(program).size()); break;
        default: Bridge::instance().setError(0x0500); break;
        }
    });
}
void glGetProgramInfoLog(unsigned int program, int bufSize, int* length, char* infoLog) {
    guarded([&] { copyTextResult(Bridge::instance().shaderPrograms().programInfoLog(program), bufSize, length, infoLog); });
}
int glGetUniformLocation(unsigned int program, const char* name) {
    return guardedValue(-1, [&] {
        if (!name) { Bridge::instance().setError(0x0501); return -1; }
        return Bridge::instance().shaderPrograms().getUniformLocation(program, name);
    });
}

void* falkanaGetGlesProcAddress(const char* name) {
    if (!name) return nullptr;
#define FALKANA_GLES_PROC(symbol) if (std::strcmp(name, #symbol) == 0) return reinterpret_cast<void*>(&symbol)
    FALKANA_GLES_PROC(glCreateShader);
    FALKANA_GLES_PROC(glDeleteShader);
    FALKANA_GLES_PROC(glShaderSource);
    FALKANA_GLES_PROC(glCompileShader);
    FALKANA_GLES_PROC(glGetShaderiv);
    FALKANA_GLES_PROC(glGetShaderInfoLog);
    FALKANA_GLES_PROC(glGetShaderSource);
    FALKANA_GLES_PROC(glCreateProgram);
    FALKANA_GLES_PROC(glDeleteProgram);
    FALKANA_GLES_PROC(glAttachShader);
    FALKANA_GLES_PROC(glDetachShader);
    FALKANA_GLES_PROC(glBindAttribLocation);
    FALKANA_GLES_PROC(glLinkProgram);
    FALKANA_GLES_PROC(glUseProgram);
    FALKANA_GLES_PROC(glGetProgramiv);
    FALKANA_GLES_PROC(glGetProgramInfoLog);
    FALKANA_GLES_PROC(glGetUniformLocation);
    FALKANA_GLES_PROC(glGenBuffers);
    FALKANA_GLES_PROC(glDeleteBuffers);
    FALKANA_GLES_PROC(glBindBuffer);
    FALKANA_GLES_PROC(glBufferData);
    FALKANA_GLES_PROC(glBufferSubData);
    FALKANA_GLES_PROC(glGenTextures);
    FALKANA_GLES_PROC(glDeleteTextures);
    FALKANA_GLES_PROC(glActiveTexture);
    FALKANA_GLES_PROC(glBindTexture);
    FALKANA_GLES_PROC(glTexParameteri);
    FALKANA_GLES_PROC(glTexImage2D);
    FALKANA_GLES_PROC(glVertexAttribPointer);
    FALKANA_GLES_PROC(glEnableVertexAttribArray);
    FALKANA_GLES_PROC(glDisableVertexAttribArray);
    FALKANA_GLES_PROC(glGetError);
    FALKANA_GLES_PROC(glGetIntegerv);
    FALKANA_GLES_PROC(glGetString);
#undef FALKANA_GLES_PROC
    return nullptr;
}
} // extern "C"
