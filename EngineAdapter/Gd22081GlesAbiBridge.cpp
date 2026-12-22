#include "Gd22081GlesAbiBridge.h"

#include <cstdint>
#include <limits>

namespace falkana::engine {

Gd22081GlesAbiBridge::Gd22081GlesAbiBridge()
    : buffers_(commands_, names_),
      textures_(commands_, names_),
      vertexInput_(commands_, names_),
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
constexpr unsigned int GL_MAX_VERTEX_ATTRIBS_VALUE = 0x8869;
constexpr unsigned int GL_MAX_TEXTURE_IMAGE_UNITS_VALUE = 0x8872;
constexpr unsigned int GL_VENDOR_VALUE = 0x1F00;
constexpr unsigned int GL_RENDERER_VALUE = 0x1F01;
constexpr unsigned int GL_VERSION_VALUE = 0x1F02;
constexpr unsigned int GL_EXTENSIONS_VALUE = 0x1F03;
const unsigned char kVendor[] = "Falkana";
const unsigned char kRenderer[] = "Axmol Vulkan 1.1";
const unsigned char kVersion[] = "OpenGL ES 2.0 compatibility ABI (Vulkan translation)";
const unsigned char kExtensions[] = "";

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
    if (validOutput(count, buffers)) Bridge::instance().buffers().genBuffers(count, buffers);
}
void glDeleteBuffers(int count, const unsigned int* buffers) {
    if (validOutput(count, buffers)) Bridge::instance().buffers().deleteBuffers(count, buffers);
}
void glBindBuffer(unsigned int target, unsigned int buffer) {
    Bridge::instance().buffers().bindBuffer(target, buffer);
}
void glBufferData(unsigned int target, std::intptr_t size, const void* data, unsigned int usage) {
    Bridge::instance().buffers().bufferData(target, size, data, usage);
}
void glBufferSubData(unsigned int target, std::intptr_t offset, std::intptr_t size, const void* data) {
    Bridge::instance().buffers().bufferSubData(target, offset, size, data);
}
void glGenTextures(int count, unsigned int* textures) {
    if (validOutput(count, textures)) Bridge::instance().textures().genTextures(count, textures);
}
void glDeleteTextures(int count, const unsigned int* textures) {
    if (validOutput(count, textures)) Bridge::instance().textures().deleteTextures(count, textures);
}
void glActiveTexture(unsigned int texture) { Bridge::instance().textures().activeTexture(texture); }
void glBindTexture(unsigned int target, unsigned int texture) { Bridge::instance().textures().bindTexture(target, texture); }
void glTexParameteri(unsigned int target, unsigned int pname, int param) {
    Bridge::instance().textures().texParameteri(target, pname, param);
}
void glTexImage2D(unsigned int target, int level, int internalFormat, int width, int height,
                  int border, unsigned int format, unsigned int type, const void* pixels) {
    Bridge::instance().textures().texImage2D(target, level, internalFormat, width, height,
                                              border, format, type, pixels);
}
void glVertexAttribPointer(unsigned int index, int size, unsigned int type,
                           unsigned char normalized, int stride, const void* pointer) {
    auto& b = Bridge::instance();
    const auto offset = reinterpret_cast<std::uintptr_t>(pointer);
    if (offset > std::numeric_limits<std::size_t>::max()) {
        b.setError(0x0501);
        return;
    }
    b.vertexInput().vertexAttribPointer(index, size, type, normalized != 0, stride,
        b.buffers().boundArrayBuffer(), static_cast<std::size_t>(offset));
}
void glEnableVertexAttribArray(unsigned int index) { Bridge::instance().vertexInput().enableVertexAttribArray(index); }
void glDisableVertexAttribArray(unsigned int index) { Bridge::instance().vertexInput().disableVertexAttribArray(index); }
unsigned int glGetError(void) { return Bridge::instance().getError(); }

void glGetIntegerv(unsigned int pname, int* data) {
    if (!data) { Bridge::instance().setError(0x0501); return; }
    auto& b = Bridge::instance();
    switch (pname) {
    case GL_ARRAY_BUFFER_BINDING_VALUE: *data = static_cast<int>(b.buffers().boundArrayBuffer()); break;
    case GL_ELEMENT_ARRAY_BUFFER_BINDING_VALUE: *data = static_cast<int>(b.buffers().boundElementBuffer()); break;
    case GL_TEXTURE_BINDING_2D_VALUE: *data = static_cast<int>(b.textures().boundTexture2D()); break;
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

} // extern "C"
