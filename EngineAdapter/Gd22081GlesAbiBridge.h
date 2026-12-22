#pragma once

#include "Gd22081AxmolVulkanResourceExecutor.h"
#include "Gd22081GlesBufferTranslator.h"
#include "Gd22081GlesTextureTranslator.h"
#include "Gd22081GlesVertexInputTranslator.h"
#include "Gd22081GlObjectNameRegistry.h"
#include "Gd22081GraphicsBridgeRenderHook.h"

#include <atomic>
#include <cstdint>

namespace falkana::engine {

// Process-wide ABI adapter installed before the original GD shared object is
// loaded. Only entry points with real translator implementations are exported;
// the remaining manifest imports are intentionally not fabricated as success.
class Gd22081GlesAbiBridge final {
public:
    static Gd22081GlesAbiBridge& instance();

    Gd22081GlesAbiBridge(const Gd22081GlesAbiBridge&) = delete;
    Gd22081GlesAbiBridge& operator=(const Gd22081GlesAbiBridge&) = delete;

    bool scheduleFrame(ax::Renderer& renderer);
    std::uint32_t getError() noexcept;
    void setError(std::uint32_t error) noexcept;

    falkana::gd22081::Gd22081GlesBufferTranslator& buffers() noexcept { return buffers_; }
    falkana::gd22081::Gd22081GlesTextureTranslator& textures() noexcept { return textures_; }
    falkana::gd22081::Gd22081GlesVertexInputTranslator& vertexInput() noexcept { return vertexInput_; }

private:
    Gd22081GlesAbiBridge();

    falkana::gd22081::GraphicsCommandBridge commands_;
    falkana::gd22081::GlObjectNameRegistry names_;
    falkana::gd22081::Gd22081GlesBufferTranslator buffers_;
    falkana::gd22081::Gd22081GlesTextureTranslator textures_;
    falkana::gd22081::Gd22081GlesVertexInputTranslator vertexInput_;
    Gd22081VulkanResourceStore resources_;
    Gd22081AxmolVulkanResourceExecutor executor_;
    std::atomic<std::uint32_t> error_{0};
};

} // namespace falkana::engine

#if defined(__GNUC__)
#define FALKANA_GLES_EXPORT __attribute__((visibility("default")))
#else
#define FALKANA_GLES_EXPORT
#endif

extern "C" {
FALKANA_GLES_EXPORT void glGenBuffers(int count, unsigned int* buffers);
FALKANA_GLES_EXPORT void glDeleteBuffers(int count, const unsigned int* buffers);
FALKANA_GLES_EXPORT void glBindBuffer(unsigned int target, unsigned int buffer);
FALKANA_GLES_EXPORT void glBufferData(unsigned int target, std::intptr_t size, const void* data, unsigned int usage);
FALKANA_GLES_EXPORT void glBufferSubData(unsigned int target, std::intptr_t offset, std::intptr_t size, const void* data);
FALKANA_GLES_EXPORT void glGenTextures(int count, unsigned int* textures);
FALKANA_GLES_EXPORT void glDeleteTextures(int count, const unsigned int* textures);
FALKANA_GLES_EXPORT void glActiveTexture(unsigned int texture);
FALKANA_GLES_EXPORT void glBindTexture(unsigned int target, unsigned int texture);
FALKANA_GLES_EXPORT void glTexParameteri(unsigned int target, unsigned int pname, int param);
FALKANA_GLES_EXPORT void glTexImage2D(unsigned int target, int level, int internalFormat, int width, int height, int border, unsigned int format, unsigned int type, const void* pixels);
FALKANA_GLES_EXPORT void glVertexAttribPointer(unsigned int index, int size, unsigned int type, unsigned char normalized, int stride, const void* pointer);
FALKANA_GLES_EXPORT void glEnableVertexAttribArray(unsigned int index);
FALKANA_GLES_EXPORT void glDisableVertexAttribArray(unsigned int index);
FALKANA_GLES_EXPORT unsigned int glGetError(void);
FALKANA_GLES_EXPORT void glGetIntegerv(unsigned int pname, int* data);
FALKANA_GLES_EXPORT const unsigned char* glGetString(unsigned int name);
FALKANA_GLES_EXPORT void* falkanaGetGlesProcAddress(const char* name);
}
