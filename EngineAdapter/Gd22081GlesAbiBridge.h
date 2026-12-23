#pragma once

#include "Gd22081AxmolVulkanResourceExecutor.h"
#include "Gd22081GlesBufferTranslator.h"
#include "Gd22081GlesTextureTranslator.h"
#include "Gd22081GlesShaderProgramState.h"
#include "Gd22081GlesVertexInputTranslator.h"
#include "Gd22081GlObjectNameRegistry.h"
#include "Gd22081GraphicsBridgeRenderHook.h"

#include <atomic>
#include <cstdint>
#include <mutex>
#include <unordered_map>
#include <utility>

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
    bool useProgram(std::uint32_t program);
    bool drawArrays(std::uint32_t mode, std::int32_t first, std::int32_t count);
    bool drawElements(std::uint32_t mode, std::int32_t count,
                      std::uint32_t indexType, const void* indices);
    bool setUniform(std::int32_t location, const void* data, std::size_t size);
    std::uint32_t getError() noexcept;
    void setError(std::uint32_t error) noexcept;
    void viewport(int x, int y, int width, int height);
    void scissor(int x, int y, int width, int height);
    void setScissorEnabled(bool enabled);
    bool scissorEnabled() const noexcept;
    void getViewport(int* values) const noexcept;
    void getScissorBox(int* values) const noexcept;
    void rasterState(std::uint64_t operation, std::uint64_t a = 0, std::uint64_t b = 0,
                     std::uint64_t c = 0, std::uint64_t d = 0);
    void clear(std::uint32_t mask);
    void setClearColor(float r, float g, float b, float a);
    void setClearDepth(float depth);
    void setClearStencil(int stencil);
    bool rasterEnabled(std::uint32_t capability) const noexcept;
    bool depthWriteEnabled() const noexcept;
    void getColorWriteMask(unsigned char* values) const noexcept;
    void getClearColor(float* values) const noexcept;
    float clearDepthValue() const noexcept;
    float lineWidthValue() const noexcept;
    std::uint32_t boundFramebuffer() const noexcept { return boundFramebuffer_; }
    std::uint32_t boundRenderbuffer() const noexcept { return boundRenderbuffer_; }
    void deleteTextures(int count, const unsigned int* names);
    void refreshTextureAttachments(unsigned int texture);
    void genFramebuffers(int count, unsigned int* names);
    void deleteFramebuffers(int count, const unsigned int* names);
    void bindFramebuffer(unsigned int target, unsigned int name);
    void framebufferTexture2D(unsigned int target, unsigned int attachment,
                              unsigned int textureTarget, unsigned int texture, int level);
    void genRenderbuffers(int count, unsigned int* names);
    void deleteRenderbuffers(int count, const unsigned int* names);
    void bindRenderbuffer(unsigned int target, unsigned int name);
    void renderbufferStorage(unsigned int target, unsigned int format, int width, int height);
    void framebufferRenderbuffer(unsigned int target, unsigned int attachment,
                                 unsigned int renderbufferTarget, unsigned int renderbuffer);
    unsigned int checkFramebufferStatus(unsigned int target);

    falkana::gd22081::Gd22081GlesBufferTranslator& buffers() noexcept { return buffers_; }
    falkana::gd22081::Gd22081GlesTextureTranslator& textures() noexcept { return textures_; }
    falkana::gd22081::Gd22081GlesVertexInputTranslator& vertexInput() noexcept { return vertexInput_; }
    falkana::gd22081::Gd22081GlesShaderProgramState& shaderPrograms() noexcept { return shaderPrograms_; }

private:
    Gd22081GlesAbiBridge();

    falkana::gd22081::GraphicsCommandBridge commands_;
    falkana::gd22081::GlObjectNameRegistry names_;
    falkana::gd22081::Gd22081GlesBufferTranslator buffers_;
    falkana::gd22081::Gd22081GlesTextureTranslator textures_;
    falkana::gd22081::Gd22081GlesVertexInputTranslator vertexInput_;
    falkana::gd22081::Gd22081GlesShaderProgramState shaderPrograms_;
    Gd22081VulkanResourceStore resources_;
    Gd22081AxmolVulkanResourceExecutor executor_;
    std::atomic<std::uint32_t> error_{0};
    mutable std::mutex rasterMutex_;
    int viewport_[4]{0, 0, 0, 0};
    int scissor_[4]{0, 0, 0, 0};
    bool scissorEnabled_{false};
    bool depthTestEnabled_{false};
    bool stencilTestEnabled_{false};
    bool blendEnabled_{false};
    bool depthWriteEnabled_{true};
    bool colorWriteMask_[4]{true, true, true, true};
    float lineWidth_{1.f};
    std::uint32_t boundFramebuffer_{0};
    std::uint32_t boundRenderbuffer_{0};
    struct FramebufferAttachmentState {
        std::uint32_t texture{0};
        std::uint32_t renderbuffer{0};
        std::uint32_t width{0};
        std::uint32_t height{0};
        bool allocated{false};
        std::uint32_t format{0};
    };
    struct FramebufferState {
        FramebufferAttachmentState color;
        FramebufferAttachmentState depthStencil;
    };
    std::unordered_map<std::uint32_t, FramebufferState> framebufferAttachments_;
    std::unordered_map<std::uint32_t, bool> renderbufferHasStorage_;
    std::unordered_map<std::uint32_t, std::pair<std::uint32_t, std::uint32_t>> renderbufferDimensions_;
    std::unordered_map<std::uint32_t, std::uint32_t> renderbufferFormats_;
    float clearColor_[4]{0.f, 0.f, 0.f, 0.f};
    float clearDepth_{1.f};
    int clearStencil_{0};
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
FALKANA_GLES_EXPORT void glPixelStorei(unsigned int pname, int param);
FALKANA_GLES_EXPORT void glGenerateMipmap(unsigned int target);
FALKANA_GLES_EXPORT void glTexImage2D(unsigned int target, int level, int internalFormat, int width, int height, int border, unsigned int format, unsigned int type, const void* pixels);
FALKANA_GLES_EXPORT void glCompressedTexImage2D(unsigned int target, int level, unsigned int internalFormat, int width, int height, int border, int imageSize, const void* data);
FALKANA_GLES_EXPORT void glVertexAttribPointer(unsigned int index, int size, unsigned int type, unsigned char normalized, int stride, const void* pointer);
FALKANA_GLES_EXPORT void glEnableVertexAttribArray(unsigned int index);
FALKANA_GLES_EXPORT void glDisableVertexAttribArray(unsigned int index);
FALKANA_GLES_EXPORT unsigned int glGetError(void);
FALKANA_GLES_EXPORT void glGetBooleanv(unsigned int pname, unsigned char* data);
FALKANA_GLES_EXPORT void glGetFloatv(unsigned int pname, float* data);
FALKANA_GLES_EXPORT void glLineWidth(float width);
FALKANA_GLES_EXPORT void glReadPixels(int x, int y, int width, int height, unsigned int format, unsigned int type, void* pixels);
FALKANA_GLES_EXPORT void glGetIntegerv(unsigned int pname, int* data);
FALKANA_GLES_EXPORT const unsigned char* glGetString(unsigned int name);

FALKANA_GLES_EXPORT unsigned int glCreateShader(unsigned int type);
FALKANA_GLES_EXPORT void glDeleteShader(unsigned int shader);
FALKANA_GLES_EXPORT void glShaderSource(unsigned int shader, int count, const char* const* strings, const int* lengths);
FALKANA_GLES_EXPORT void glCompileShader(unsigned int shader);
FALKANA_GLES_EXPORT void glGetShaderiv(unsigned int shader, unsigned int pname, int* params);
FALKANA_GLES_EXPORT void glGetShaderInfoLog(unsigned int shader, int bufSize, int* length, char* infoLog);
FALKANA_GLES_EXPORT void glGetShaderSource(unsigned int shader, int bufSize, int* length, char* source);
FALKANA_GLES_EXPORT unsigned int glCreateProgram(void);
FALKANA_GLES_EXPORT void glDeleteProgram(unsigned int program);
FALKANA_GLES_EXPORT void glAttachShader(unsigned int program, unsigned int shader);
FALKANA_GLES_EXPORT void glDetachShader(unsigned int program, unsigned int shader);
FALKANA_GLES_EXPORT void glBindAttribLocation(unsigned int program, unsigned int index, const char* name);
FALKANA_GLES_EXPORT void glLinkProgram(unsigned int program);
FALKANA_GLES_EXPORT void glUseProgram(unsigned int program);
FALKANA_GLES_EXPORT void glGetProgramiv(unsigned int program, unsigned int pname, int* params);
FALKANA_GLES_EXPORT void glGetProgramInfoLog(unsigned int program, int bufSize, int* length, char* infoLog);
FALKANA_GLES_EXPORT int glGetUniformLocation(unsigned int program, const char* name);
FALKANA_GLES_EXPORT void glUniform1f(int location, float x);
FALKANA_GLES_EXPORT void glUniform1i(int location, int x);
FALKANA_GLES_EXPORT void glUniform2i(int location, int x, int y);
FALKANA_GLES_EXPORT void glUniform3i(int location, int x, int y, int z);
FALKANA_GLES_EXPORT void glUniform4i(int location, int x, int y, int z, int w);
FALKANA_GLES_EXPORT void glUniform1iv(int location, int count, const int* value);
FALKANA_GLES_EXPORT void glUniform2iv(int location, int count, const int* value);
FALKANA_GLES_EXPORT void glUniform3iv(int location, int count, const int* value);
FALKANA_GLES_EXPORT void glUniform4iv(int location, int count, const int* value);
FALKANA_GLES_EXPORT void glUniformMatrix3fv(int location, int count, unsigned char transpose, const float* value);
FALKANA_GLES_EXPORT void glUniform2f(int location, float x, float y);
FALKANA_GLES_EXPORT void glUniform3f(int location, float x, float y, float z);
FALKANA_GLES_EXPORT void glUniform4f(int location, float x, float y, float z, float w);
FALKANA_GLES_EXPORT void glUniform1fv(int location, int count, const float* value);
FALKANA_GLES_EXPORT void glUniform2fv(int location, int count, const float* value);
FALKANA_GLES_EXPORT void glUniform3fv(int location, int count, const float* value);
FALKANA_GLES_EXPORT void glUniform4fv(int location, int count, const float* value);
FALKANA_GLES_EXPORT void glUniformMatrix4fv(int location, int count, unsigned char transpose, const float* value);
FALKANA_GLES_EXPORT void glDrawArrays(unsigned int mode, int first, int count);
FALKANA_GLES_EXPORT void glDrawElements(unsigned int mode, int count, unsigned int type, const void* indices);
FALKANA_GLES_EXPORT void glViewport(int x, int y, int width, int height);
FALKANA_GLES_EXPORT void glScissor(int x, int y, int width, int height);
FALKANA_GLES_EXPORT void glEnable(unsigned int capability);
FALKANA_GLES_EXPORT void glDisable(unsigned int capability);
FALKANA_GLES_EXPORT unsigned char glIsEnabled(unsigned int capability);
FALKANA_GLES_EXPORT void glClearColor(float red, float green, float blue, float alpha);
FALKANA_GLES_EXPORT void glClearDepthf(float depth);
FALKANA_GLES_EXPORT void glClearStencil(int stencil);
FALKANA_GLES_EXPORT void glClear(unsigned int mask);
FALKANA_GLES_EXPORT void glDepthFunc(unsigned int func);
FALKANA_GLES_EXPORT void glDepthMask(unsigned char flag);
FALKANA_GLES_EXPORT void glStencilFunc(unsigned int func, int ref, unsigned int mask);
FALKANA_GLES_EXPORT void glStencilMask(unsigned int mask);
FALKANA_GLES_EXPORT void glStencilOp(unsigned int fail, unsigned int zfail, unsigned int zpass);
FALKANA_GLES_EXPORT void glGenFramebuffers(int count, unsigned int* framebuffers);
FALKANA_GLES_EXPORT void glDeleteFramebuffers(int count, const unsigned int* framebuffers);
FALKANA_GLES_EXPORT void glBindFramebuffer(unsigned int target, unsigned int framebuffer);
FALKANA_GLES_EXPORT unsigned int glCheckFramebufferStatus(unsigned int target);
FALKANA_GLES_EXPORT void glFramebufferTexture2D(unsigned int target, unsigned int attachment, unsigned int textureTarget, unsigned int texture, int level);
FALKANA_GLES_EXPORT void glGenRenderbuffers(int count, unsigned int* renderbuffers);
FALKANA_GLES_EXPORT void glDeleteRenderbuffers(int count, const unsigned int* renderbuffers);
FALKANA_GLES_EXPORT void glBindRenderbuffer(unsigned int target, unsigned int renderbuffer);
FALKANA_GLES_EXPORT void glRenderbufferStorage(unsigned int target, unsigned int internalFormat, int width, int height);
FALKANA_GLES_EXPORT void glFramebufferRenderbuffer(unsigned int target, unsigned int attachment, unsigned int renderbufferTarget, unsigned int renderbuffer);
FALKANA_GLES_EXPORT void glBlendFunc(unsigned int source, unsigned int destination);
FALKANA_GLES_EXPORT void glBlendFuncSeparate(unsigned int sourceRgb, unsigned int destinationRgb, unsigned int sourceAlpha, unsigned int destinationAlpha);
FALKANA_GLES_EXPORT void glBlendEquation(unsigned int mode);
FALKANA_GLES_EXPORT void glBlendEquationSeparate(unsigned int modeRgb, unsigned int modeAlpha);
FALKANA_GLES_EXPORT void glColorMask(unsigned char red, unsigned char green, unsigned char blue, unsigned char alpha);
FALKANA_GLES_EXPORT void* falkanaGetGlesProcAddress(const char* name);
FALKANA_GLES_EXPORT int falkanaBindGlesImportsForLibrary(const char* soname, unsigned int* patchedCount);
}
