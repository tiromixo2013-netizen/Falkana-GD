#include "Gd22081GlesAbiBridge.h"
#include "Gd22081EsslToSpirv.h"
#include <axmol/base/Data.h>
#include <axmol/rhi/GraphicsCore.h>
#include <axmol/rhi/ProgramState.h>
#include <axmol/rhi/axslc-spec.h>

#include <cstdint>
#include <limits>
#include <memory>
#include <cstring>
#include <algorithm>
#include <string>
#include <utility>
#include <limits>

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
          std::shared_ptr<falkana::shader::CompiledEsslShader> artifact;
          if (success)
              artifact = std::make_shared<falkana::shader::CompiledEsslShader>(std::move(compiled));
          return falkana::gd22081::GlesCompileResult{
              success, std::move(diagnostics), std::static_pointer_cast<void>(std::move(artifact))};
      },
      [](std::string_view, std::string_view,
         const std::shared_ptr<void>& vertexPayload,
         const std::shared_ptr<void>& fragmentPayload,
         const std::map<std::string, std::uint32_t>& attributeBindings) {
          using falkana::shader::CompiledEsslShader;
          if (!vertexPayload || !fragmentPayload)
              return falkana::gd22081::GlesCompileResult{false, "Compiled vertex/fragment artifact is missing."};

          const auto vertex = std::static_pointer_cast<CompiledEsslShader>(vertexPayload);
          const auto fragment = std::static_pointer_cast<CompiledEsslShader>(fragmentPayload);
          if (vertex->axslcArchive.empty() || fragment->axslcArchive.empty())
              return falkana::gd22081::GlesCompileResult{false, "AXSLC archive is empty for a shader stage."};

          for (const auto& [name, location] : attributeBindings) {
              const auto input = std::find_if(vertex->inputs.begin(), vertex->inputs.end(),
                  [&name](const auto& item) { return item.name == name; });
              if (input == vertex->inputs.end() || input->location < 0 ||
                  static_cast<std::uint32_t>(input->location) != location)
                  return falkana::gd22081::GlesCompileResult{
                      false, "glBindAttribLocation conflicts with the compiled SPIR-V input location: " + name};
          }

          auto* device = ax::GraphicsCore::device();
          if (!device || !ax::GraphicsCore::isVulkan())
              return falkana::gd22081::GlesCompileResult{
                  false, "Axmol Vulkan graphics device is not initialized."};

          ax::Data vertexData;
          ax::Data fragmentData;
          if (vertex->axslcArchive.size() > static_cast<std::size_t>(std::numeric_limits<ssize_t>::max()) ||
              fragment->axslcArchive.size() > static_cast<std::size_t>(std::numeric_limits<ssize_t>::max()))
              return falkana::gd22081::GlesCompileResult{false, "AXSLC archive exceeds Axmol Data size limits."};

          const auto vertexSize = static_cast<ssize_t>(vertex->axslcArchive.size());
          const auto fragmentSize = static_cast<ssize_t>(fragment->axslcArchive.size());
          if (vertexData.copy(vertex->axslcArchive.data(), vertexSize) != vertexSize ||
              fragmentData.copy(fragment->axslcArchive.data(), fragmentSize) != fragmentSize)
              return falkana::gd22081::GlesCompileResult{false, "Unable to copy AXSLC archives into Axmol Data."};

          auto* program = device->createProgram(std::move(vertexData), std::move(fragmentData));
          if (!program || !program->isValid())
              return falkana::gd22081::GlesCompileResult{
                  false, "Axmol rejected the Vulkan SPIR-V program or its AXSLC reflection."};

          auto* programState = new ax::ProgramState(program);
          std::shared_ptr<void> retainedProgramState(
              static_cast<void*>(programState),
              [](void* value) { static_cast<ax::ProgramState*>(value)->release(); });
          return falkana::gd22081::GlesCompileResult{
              true, {}, std::move(retainedProgramState)};
      }),
      executor_(resources_, shaderPrograms_) {}

Gd22081GlesAbiBridge& Gd22081GlesAbiBridge::instance() {
    static Gd22081GlesAbiBridge bridge;
    return bridge;
}

bool Gd22081GlesAbiBridge::useProgram(std::uint32_t program) {
    if (!shaderPrograms_.useProgram(program))
        return false;
    falkana::gd22081::GraphicsCommand command{};
    command.type = falkana::gd22081::GraphicsCommandType::UseProgram;
    command.object = program;
    if (program != 0) {
        command.retainedObject = shaderPrograms_.linkedProgramArtifact(program);
        if (!command.retainedObject) return false;
    }
    if (!commands_.submit(std::move(command))) {
        setError(0x0505);
        return false;
    }
    return true;
}

bool Gd22081GlesAbiBridge::drawArrays(std::uint32_t mode, std::int32_t first,
                                               std::int32_t count) {
    if (first < 0 || count < 0) { setError(0x0501); return false; }
    if (mode > 0x0006) { setError(0x0500); return false; }
    if (shaderPrograms_.currentProgram() == 0) { setError(0x0502); return false; }
    if (boundFramebuffer_ && checkFramebufferStatus(0x8D40) != 0x8CD5) { setError(0x0506); return false; }
    falkana::gd22081::GraphicsCommand command{};
    command.type = falkana::gd22081::GraphicsCommandType::DrawArrays;
    command.target = mode;
    command.first = static_cast<std::uint32_t>(first);
    command.count = static_cast<std::uint32_t>(count);
    command.vertexAttributeCount = vertexInput_.maxAttributes();
    for (std::uint32_t i = 0; i < command.vertexAttributeCount; ++i) {
        const auto state = vertexInput_.attribute(i);
        command.vertexAttributes[i] = {state.buffer, state.size, state.type, state.stride,
            state.byteOffset, state.normalized, state.enabled, state.defined};
    }
    command.textureUnitCount = textures_.maxTextureUnits();
    for (std::uint32_t i = 0; i < command.textureUnitCount; ++i)
        command.textureBindings[i] = textures_.boundTexture2D(i);
    if (!commands_.submit(std::move(command))) { setError(0x0505); return false; }
    return true;
}

bool Gd22081GlesAbiBridge::drawElements(std::uint32_t mode, std::int32_t count,
                                         std::uint32_t indexType, const void* indices) {
    constexpr std::uint32_t GL_UNSIGNED_SHORT_VALUE = 0x1403;
    if (count < 0) { setError(0x0501); return false; }
    if (mode == 0x0006) { setError(0x0502); return false; }
    if (mode > 0x0006) { setError(0x0500); return false; }
    if (indexType != GL_UNSIGNED_SHORT_VALUE && indexType != 0x1401) {
        setError(0x0500); return false;
    }
    if (shaderPrograms_.currentProgram() == 0 || buffers_.boundElementBuffer() == 0) {
        setError(0x0502); return false;
    }
    if (boundFramebuffer_ && checkFramebufferStatus(0x8D40) != 0x8CD5) { setError(0x0506); return false; }
    const auto offset = reinterpret_cast<std::uintptr_t>(indices);
    if (indexType == GL_UNSIGNED_SHORT_VALUE && (offset % sizeof(std::uint16_t)) != 0) { setError(0x0501); return false; }
    falkana::gd22081::GraphicsCommand command{};
    command.type = falkana::gd22081::GraphicsCommandType::DrawElements;
    command.object = buffers_.boundElementBuffer();
    command.target = mode;
    command.count = static_cast<std::uint32_t>(count);
    command.indexType = indexType;
    command.byteOffset = static_cast<std::size_t>(offset);
    command.vertexAttributeCount = vertexInput_.maxAttributes();
    for (std::uint32_t i = 0; i < command.vertexAttributeCount; ++i) {
        const auto state = vertexInput_.attribute(i);
        command.vertexAttributes[i] = {state.buffer, state.size, state.type, state.stride,
            state.byteOffset, state.normalized, state.enabled, state.defined};
    }
    command.textureUnitCount = textures_.maxTextureUnits();
    for (std::uint32_t i = 0; i < command.textureUnitCount; ++i)
        command.textureBindings[i] = textures_.boundTexture2D(i);
    if (!commands_.submit(std::move(command))) { setError(0x0505); return false; }
    return true;
}

bool Gd22081GlesAbiBridge::setUniform(std::int32_t location, const void* data,
                                           std::size_t size) {
    if (location < 0) return true; // GLES ignores writes to an inactive uniform.
    if (!data || size == 0) { setError(0x0501); return false; }
    const auto program = shaderPrograms_.currentProgram();
    if (program == 0) { setError(0x0502); return false; }
    auto artifact = shaderPrograms_.linkedProgramArtifact(program);
    if (!artifact) { setError(0x0502); return false; }
    auto* state = static_cast<ax::ProgramState*>(artifact.get());
    if (!state || !state->getProgram()) { setError(0x0502); return false; }
    bool found = false;
    for (const auto& [key, info] : state->getProgram()->getActiveUniformInfos()) {
        (void)key;
        if (info.location != location) continue;
        found = true;
        if (info.offset < 0 || info.cpuOffset < 0) {
            if (size != sizeof(std::int32_t)) { setError(0x0502); return false; }
            for (const auto& textureInfo : state->getProgram()->getActiveTextureInfos()) {
                const auto samplerLocation = state->getUniformLocation(textureInfo.first);
                if (samplerLocation.location != location) continue;
                std::int32_t unit = -1;
                std::memcpy(&unit, data, sizeof(unit));
                if (unit < 0 || static_cast<std::uint32_t>(unit) >= textures_.maxTextureUnits()) {
                    setError(0x0501);
                    return false;
                }
                falkana::gd22081::GraphicsCommand command{};
                command.type = falkana::gd22081::GraphicsCommandType::SetUniform;
                command.object = program;
                command.first = static_cast<std::uint32_t>(location);
                command.args[0] = 1; // sampler-unit assignment
                command.args[1] = static_cast<std::uint32_t>(unit);
                command.payload.resize(textureInfo.first.size());
                if (!textureInfo.first.empty())
                    std::memcpy(command.payload.data(), textureInfo.first.data(), textureInfo.first.size());
                if (!commands_.submit(std::move(command))) { setError(0x0505); return false; }
                return true;
            }
            setError(0x0502);
            return false;
        }
        if (size > info.sizeBytes) { setError(0x0502); return false; }
        break;
    }
    if (!found) { setError(0x0501); return false; }
    falkana::gd22081::GraphicsCommand command{};
    command.type = falkana::gd22081::GraphicsCommandType::SetUniform;
    command.object = program;
    command.first = static_cast<std::uint32_t>(location);
    try {
        command.payload.resize(size);
        std::memcpy(command.payload.data(), data, size);
    } catch (const std::bad_alloc&) {
        setError(0x0505);
        return false;
    }
    if (!commands_.submit(std::move(command))) { setError(0x0505); return false; }
    return true;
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

void Gd22081GlesAbiBridge::viewport(int x, int y, int width, int height) {
    if (width < 0 || height < 0) { setError(0x0501); return; }
    falkana::gd22081::GraphicsCommand command{};
    command.type = falkana::gd22081::GraphicsCommandType::SetViewport;
    command.args[0] = static_cast<std::uint64_t>(static_cast<std::int64_t>(x));
    command.args[1] = static_cast<std::uint64_t>(static_cast<std::int64_t>(y));
    command.args[2] = static_cast<std::uint64_t>(width);
    command.args[3] = static_cast<std::uint64_t>(height);
    if (!commands_.submit(std::move(command))) { setError(0x0505); return; }
    std::lock_guard<std::mutex> lock(rasterMutex_);
    viewport_[0] = x; viewport_[1] = y; viewport_[2] = width; viewport_[3] = height;
}

void Gd22081GlesAbiBridge::scissor(int x, int y, int width, int height) {
    if (width < 0 || height < 0) { setError(0x0501); return; }
    std::lock_guard<std::mutex> lock(rasterMutex_);
    falkana::gd22081::GraphicsCommand command{};
    command.type = falkana::gd22081::GraphicsCommandType::SetScissor;
    command.args[0] = static_cast<std::uint64_t>(static_cast<std::int64_t>(x));
    command.args[1] = static_cast<std::uint64_t>(static_cast<std::int64_t>(y));
    command.args[2] = static_cast<std::uint64_t>(width);
    command.args[3] = static_cast<std::uint64_t>(height);
    command.args[4] = scissorEnabled_ ? 1u : 0u;
    if (!commands_.submit(std::move(command))) { setError(0x0505); return; }
    scissor_[0] = x; scissor_[1] = y; scissor_[2] = width; scissor_[3] = height;
}

void Gd22081GlesAbiBridge::setScissorEnabled(bool enabled) {
    std::lock_guard<std::mutex> lock(rasterMutex_);
    falkana::gd22081::GraphicsCommand command{};
    command.type = falkana::gd22081::GraphicsCommandType::SetScissor;
    command.args[0] = static_cast<std::uint64_t>(static_cast<std::int64_t>(scissor_[0]));
    command.args[1] = static_cast<std::uint64_t>(static_cast<std::int64_t>(scissor_[1]));
    command.args[2] = static_cast<std::uint64_t>(scissor_[2]);
    command.args[3] = static_cast<std::uint64_t>(scissor_[3]);
    command.args[4] = enabled ? 1u : 0u;
    if (!commands_.submit(std::move(command))) { setError(0x0505); return; }
    scissorEnabled_ = enabled;
}


void Gd22081GlesAbiBridge::deleteTextures(int count, const unsigned int* values) {
    textures_.deleteTextures(count, values);
    if (count < 0 || (count > 0 && !values)) return;
    for (int i = 0; i < count; ++i) {
        const auto name = values[i];
        if (!name) continue;
        std::uint32_t width = 0, height = 0;
        if (textures_.textureStorage(name, width, height)) continue;
        for (auto& [fboName, fbo] : framebufferAttachments_) {
            (void)fboName;
            if (fbo.color.texture == name) fbo.color = {};
            if (fbo.depthStencil.texture == name) fbo.depthStencil = {};
        }
    }
}

void Gd22081GlesAbiBridge::refreshTextureAttachments(unsigned int texture) {
    if (!texture) return;
    std::uint32_t width = 0, height = 0;
    const bool allocated = textures_.textureStorage(texture, width, height);
    if (!allocated) return;
    const bool renderable = textures_.textureColorRenderable(texture);
    if (!renderable) {
        for (auto& [fboName, fbo] : framebufferAttachments_) {
            (void)fboName;
            if (fbo.color.texture == texture) {
                fbo.color.allocated = false;
                fbo.color.format = 0;
            }
        }
        return;
    }
    for (auto& [fboName, fbo] : framebufferAttachments_) {
        auto refresh = [&](FramebufferAttachmentState& slot, unsigned int attachment) {
            if (slot.texture != texture) return true;
            slot.width = width;
            slot.height = height;
            slot.allocated = attachment == 0x8CE0;
            slot.format = 0x1908;
            if (!slot.allocated) return true;
            falkana::gd22081::GraphicsCommand command{};
            command.type = falkana::gd22081::GraphicsCommandType::AttachFramebufferTexture;
            command.object = fboName;
            command.target = attachment;
            command.args[0] = texture;
            command.args[1] = 0;
            if (!commands_.submit(std::move(command))) {
                setError(0x0505);
                return false;
            }
            return true;
        };
        if (!refresh(fbo.color, 0x8CE0) || !refresh(fbo.depthStencil, 0x8D00)) return;
    }
}

void Gd22081GlesAbiBridge::genFramebuffers(int count, unsigned int* output) {
    if (count < 0 || (count > 0 && !output)) { setError(0x0501); return; }
    std::vector<std::uint32_t> generated;
    try {
        if (!names_.generate(falkana::gd22081::GlObjectNamespace::Framebuffer,
                             static_cast<std::size_t>(count), generated)) { setError(0x0505); return; }
        for (int i = 0; i < count; ++i) output[i] = generated[static_cast<std::size_t>(i)];
    } catch (...) { setError(0x0505); }
}
void Gd22081GlesAbiBridge::deleteFramebuffers(int count, const unsigned int* values) {
    if (count < 0 || (count > 0 && !values)) { setError(0x0501); return; }
    for (int i = 0; i < count; ++i) {
        const auto name = values[i];
        if (!name) continue;
        falkana::gd22081::GraphicsCommand command{};
        command.type = falkana::gd22081::GraphicsCommandType::DeleteFramebuffer;
        command.object = name;
        if (!commands_.submit(std::move(command))) { setError(0x0505); return; }
        names_.erase(falkana::gd22081::GlObjectNamespace::Framebuffer, name);
        framebufferAttachments_.erase(name);
        if (boundFramebuffer_ == name) boundFramebuffer_ = 0;
    }
}
void Gd22081GlesAbiBridge::bindFramebuffer(unsigned int target, unsigned int name) {
    if (target != 0x8D40) { setError(0x0500); return; }
    if (name && !names_.contains(falkana::gd22081::GlObjectNamespace::Framebuffer, name)) {
        setError(0x0501); return;
    }
    if (name) {
        falkana::gd22081::GraphicsCommand create{};
        create.type = falkana::gd22081::GraphicsCommandType::CreateFramebuffer;
        create.object = name;
        if (!commands_.submit(std::move(create))) { setError(0x0505); return; }
    }
    falkana::gd22081::GraphicsCommand command{};
    command.type = falkana::gd22081::GraphicsCommandType::BindFramebuffer;
    command.object = name;
    if (!commands_.submit(std::move(command))) { setError(0x0505); return; }
    boundFramebuffer_ = name;
}
void Gd22081GlesAbiBridge::framebufferTexture2D(
    unsigned int target, unsigned int attachment, unsigned int textureTarget,
    unsigned int texture, int level) {
    if (target != 0x8D40) { setError(0x0500); return; }
    if (!boundFramebuffer_) { setError(0x0502); return; }
    if (textureTarget != 0x0DE1 || level != 0 ||
        (attachment != 0x8CE0 && attachment != 0x8D00 &&
         attachment != 0x8D20 && attachment != 0x821A)) { setError(0x0500); return; }
    if (texture && !names_.contains(falkana::gd22081::GlObjectNamespace::Texture, texture)) {
        setError(0x0501); return;
    }
    auto& fbo = framebufferAttachments_[boundFramebuffer_];
    auto& slot = attachment == 0x8CE0 ? fbo.color : fbo.depthStencil;
    slot = {};
    slot.texture = texture;
    slot.allocated = texture != 0 && attachment == 0x8CE0 &&
                     textures_.textureStorage(texture, slot.width, slot.height) &&
                     textures_.textureColorRenderable(texture);
    slot.format = texture ? 0x1908 : 0;
    if (!texture || slot.allocated) {
        falkana::gd22081::GraphicsCommand command{};
        command.type = falkana::gd22081::GraphicsCommandType::AttachFramebufferTexture;
        command.object = boundFramebuffer_;
        command.target = attachment;
        command.args[0] = texture;
        command.args[1] = static_cast<std::uint32_t>(level);
        if (!commands_.submit(std::move(command))) { setError(0x0505); return; }
    }
}
void Gd22081GlesAbiBridge::genRenderbuffers(int count, unsigned int* output) {
    if (count < 0 || (count > 0 && !output)) { setError(0x0501); return; }
    std::vector<std::uint32_t> generated;
    try {
        if (!names_.generate(falkana::gd22081::GlObjectNamespace::Renderbuffer,
                             static_cast<std::size_t>(count), generated)) { setError(0x0505); return; }
        for (int i = 0; i < count; ++i) output[i] = generated[static_cast<std::size_t>(i)];
    } catch (...) { setError(0x0505); }
}
void Gd22081GlesAbiBridge::deleteRenderbuffers(int count, const unsigned int* values) {
    if (count < 0 || (count > 0 && !values)) { setError(0x0501); return; }
    for (int i = 0; i < count; ++i) {
        const auto name = values[i];
        if (!name) continue;
        falkana::gd22081::GraphicsCommand command{};
        command.type = falkana::gd22081::GraphicsCommandType::DeleteRenderbuffer;
        command.object = name;
        if (!commands_.submit(std::move(command))) { setError(0x0505); return; }
        names_.erase(falkana::gd22081::GlObjectNamespace::Renderbuffer, name);
        renderbufferHasStorage_.erase(name);
        renderbufferDimensions_.erase(name);
        renderbufferFormats_.erase(name);
        for (auto& [fboName, fbo] : framebufferAttachments_) {
            (void)fboName;
            if (fbo.color.renderbuffer == name) fbo.color = {};
            if (fbo.depthStencil.renderbuffer == name) fbo.depthStencil = {};
        }
        if (boundRenderbuffer_ == name) boundRenderbuffer_ = 0;
    }
}
void Gd22081GlesAbiBridge::bindRenderbuffer(unsigned int target, unsigned int name) {
    if (target != 0x8D41) { setError(0x0500); return; }
    if (name && !names_.contains(falkana::gd22081::GlObjectNamespace::Renderbuffer, name)) {
        setError(0x0501); return;
    }
    if (name) {
        falkana::gd22081::GraphicsCommand create{};
        create.type = falkana::gd22081::GraphicsCommandType::CreateRenderbuffer;
        create.object = name;
        if (!commands_.submit(std::move(create))) { setError(0x0505); return; }
    }
    boundRenderbuffer_ = name;
}
void Gd22081GlesAbiBridge::renderbufferStorage(
    unsigned int target, unsigned int format, int width, int height) {
    if (target != 0x8D41) { setError(0x0500); return; }
    if (!boundRenderbuffer_) { setError(0x0502); return; }
    if (width <= 0 || height <= 0 || width > 65535 || height > 65535) { setError(0x0501); return; }
    if (format != 0x8056 && format != 0x8D62 && format != 0x8057 &&
        format != 0x81A5 && format != 0x8D48 && format != 0x88F0) {
        setError(0x0500); return;
    }
    falkana::gd22081::GraphicsCommand command{};
    command.type = falkana::gd22081::GraphicsCommandType::AllocateRenderbuffer;
    command.object = boundRenderbuffer_;
    command.target = format;
    command.args[0] = static_cast<std::uint32_t>(width);
    command.args[1] = static_cast<std::uint32_t>(height);
    if (!commands_.submit(std::move(command))) { setError(0x0505); return; }
    renderbufferHasStorage_[boundRenderbuffer_] = true;
    renderbufferDimensions_[boundRenderbuffer_] = {static_cast<std::uint32_t>(width), static_cast<std::uint32_t>(height)};
    renderbufferFormats_[boundRenderbuffer_] = format;
    for (auto& [fboName, fbo] : framebufferAttachments_) {
        auto update = [&](FramebufferAttachmentState& slot, unsigned int attachment) {
            if (slot.renderbuffer != boundRenderbuffer_) return;
            slot.width = static_cast<std::uint32_t>(width);
            slot.height = static_cast<std::uint32_t>(height);
            slot.format = format;
            const bool colorFormat = format == 0x8056 || format == 0x8D62 || format == 0x8057;
            const bool depthFormat = format == 0x81A5 || format == 0x8D48 || format == 0x88F0;
            slot.allocated = attachment == 0x8CE0 ? colorFormat : depthFormat;
            if (!slot.allocated) { setError(0x0502); return; }
            falkana::gd22081::GraphicsCommand attach{};
            attach.type = falkana::gd22081::GraphicsCommandType::AttachFramebufferRenderbuffer;
            attach.object = fboName;
            attach.target = attachment;
            attach.args[0] = boundRenderbuffer_;
            if (!commands_.submit(std::move(attach))) {
                slot.allocated = false;
                setError(0x0505);
            }
        };
        update(fbo.color, 0x8CE0);
        update(fbo.depthStencil, 0x8D00);
    }
}
void Gd22081GlesAbiBridge::framebufferRenderbuffer(
    unsigned int target, unsigned int attachment, unsigned int renderbufferTarget,
    unsigned int renderbuffer) {
    if (target != 0x8D40 || renderbufferTarget != 0x8D41) { setError(0x0500); return; }
    if (!boundFramebuffer_) { setError(0x0502); return; }
    if (attachment != 0x8CE0 && attachment != 0x8D00 &&
        attachment != 0x8D20 && attachment != 0x821A) { setError(0x0500); return; }
    if (renderbuffer && !names_.contains(falkana::gd22081::GlObjectNamespace::Renderbuffer, renderbuffer)) {
        setError(0x0501); return;
    }
    auto& fbo = framebufferAttachments_[boundFramebuffer_];
    auto& slot = attachment == 0x8CE0 ? fbo.color : fbo.depthStencil;
    slot = {};
    slot.renderbuffer = renderbuffer;
    const auto dimensions = renderbufferDimensions_.find(renderbuffer);
    const auto formatIt = renderbufferFormats_.find(renderbuffer);
    if (!renderbuffer) {
        falkana::gd22081::GraphicsCommand detach{};
        detach.type = falkana::gd22081::GraphicsCommandType::AttachFramebufferRenderbuffer;
        detach.object = boundFramebuffer_;
        detach.target = attachment;
        detach.args[0] = 0;
        if (!commands_.submit(std::move(detach))) setError(0x0505);
        return;
    }
    if (renderbufferHasStorage_[renderbuffer] && dimensions != renderbufferDimensions_.end() &&
        formatIt != renderbufferFormats_.end()) {
        slot.width = dimensions->second.first;
        slot.height = dimensions->second.second;
        slot.format = formatIt->second;
        const bool colorFormat = slot.format == 0x8056 || slot.format == 0x8D62 || slot.format == 0x8057;
        const bool depthFormat = slot.format == 0x81A5 || slot.format == 0x8D48 || slot.format == 0x88F0;
        slot.allocated = attachment == 0x8CE0 ? colorFormat : depthFormat;
        if (!slot.allocated) { setError(0x0502); return; }
        falkana::gd22081::GraphicsCommand attach{};
        attach.type = falkana::gd22081::GraphicsCommandType::AttachFramebufferRenderbuffer;
        attach.object = boundFramebuffer_;
        attach.target = attachment;
        attach.args[0] = renderbuffer;
        if (!commands_.submit(std::move(attach))) { slot.allocated = false; setError(0x0505); }
    }
}
unsigned int Gd22081GlesAbiBridge::checkFramebufferStatus(unsigned int target) {
    if (target != 0x8D40) { setError(0x0500); return 0; }
    if (!boundFramebuffer_) return 0x8CD5;
    const auto it = framebufferAttachments_.find(boundFramebuffer_);
    if (it == framebufferAttachments_.end()) return 0x8CD7;
    const auto& color = it->second.color;
    const auto& depth = it->second.depthStencil;
    if ((!color.texture && !color.renderbuffer) && (!depth.texture && !depth.renderbuffer)) return 0x8CD7;
    if ((color.texture || color.renderbuffer) && !color.allocated) return 0x8CD6;
    if ((depth.texture || depth.renderbuffer) && !depth.allocated) return 0x8CD6;
    const auto colorFormatValid = color.texture ? color.format == 0x1908
        : (color.format == 0x8056 || color.format == 0x8D62 || color.format == 0x8057);
    const auto depthFormatValid = depth.format == 0x81A5 || depth.format == 0x8D48 || depth.format == 0x88F0;
    if (color.allocated && !colorFormatValid) return 0x8CD6;
    if (depth.allocated && !depthFormatValid) return 0x8CD6;
    if (color.allocated && depth.allocated &&
        (color.width != depth.width || color.height != depth.height)) return 0x8CD9;
    return 0x8CD5;
}

void Gd22081GlesAbiBridge::rasterState(std::uint64_t operation, std::uint64_t a,
                                       std::uint64_t b, std::uint64_t c, std::uint64_t d) {
    falkana::gd22081::GraphicsCommand command{};
    command.type = falkana::gd22081::GraphicsCommandType::SetRasterState;
    command.args[0] = operation;
    command.args[1] = a;
    command.args[2] = b;
    command.args[3] = c;
    command.args[4] = d;
    if (!commands_.submit(std::move(command))) { setError(0x0505); return; }
    if (operation == 0 || operation == 2 || operation == 3 || operation == 7 || operation == 10) {
        std::lock_guard<std::mutex> lock(rasterMutex_);
        if (operation == 0) depthTestEnabled_ = a != 0;
        else if (operation == 3) stencilTestEnabled_ = a != 0;
        else if (operation == 7) blendEnabled_ = a != 0;
        else if (operation == 2) depthWriteEnabled_ = a != 0;
        else if (operation == 10) {
            colorWriteMask_[0] = a != 0; colorWriteMask_[1] = b != 0;
            colorWriteMask_[2] = c != 0; colorWriteMask_[3] = d != 0;
        }
    }
}


void Gd22081GlesAbiBridge::setClearColor(float r, float g, float b, float a) {
    std::lock_guard<std::mutex> lock(rasterMutex_);
    clearColor_[0] = std::clamp(r, 0.f, 1.f);
    clearColor_[1] = std::clamp(g, 0.f, 1.f);
    clearColor_[2] = std::clamp(b, 0.f, 1.f);
    clearColor_[3] = std::clamp(a, 0.f, 1.f);
}
void Gd22081GlesAbiBridge::setClearDepth(float depth) {
    std::lock_guard<std::mutex> lock(rasterMutex_);
    clearDepth_ = std::clamp(depth, 0.f, 1.f);
}
void Gd22081GlesAbiBridge::setClearStencil(int stencil) {
    std::lock_guard<std::mutex> lock(rasterMutex_);
    clearStencil_ = stencil;
}
bool Gd22081GlesAbiBridge::rasterEnabled(std::uint32_t capability) const noexcept {
    std::lock_guard<std::mutex> lock(rasterMutex_);
    if (capability == 0x0B71u) return depthTestEnabled_;
    if (capability == 0x0B90u) return stencilTestEnabled_;
    if (capability == 0x0BE2u) return blendEnabled_;
    return false;
}

bool Gd22081GlesAbiBridge::depthWriteEnabled() const noexcept {
    std::lock_guard<std::mutex> lock(rasterMutex_);
    return depthWriteEnabled_;
}
void Gd22081GlesAbiBridge::getColorWriteMask(unsigned char* values) const noexcept {
    if (!values) return;
    std::lock_guard<std::mutex> lock(rasterMutex_);
    for (std::size_t i = 0; i < 4; ++i) values[i] = colorWriteMask_[i] ? 1 : 0;
}
void Gd22081GlesAbiBridge::getClearColor(float* values) const noexcept {
    if (!values) return;
    std::lock_guard<std::mutex> lock(rasterMutex_);
    for (std::size_t i = 0; i < 4; ++i) values[i] = clearColor_[i];
}
float Gd22081GlesAbiBridge::clearDepthValue() const noexcept {
    std::lock_guard<std::mutex> lock(rasterMutex_);
    return clearDepth_;
}
float Gd22081GlesAbiBridge::lineWidthValue() const noexcept {
    std::lock_guard<std::mutex> lock(rasterMutex_);
    return lineWidth_;
}

void Gd22081GlesAbiBridge::clear(std::uint32_t mask) {
    constexpr std::uint32_t Color = 0x00004000;
    constexpr std::uint32_t Depth = 0x00000100;
    constexpr std::uint32_t Stencil = 0x00000400;
    if ((mask & ~(Color | Depth | Stencil)) != 0) { setError(0x0500); return; }
    falkana::gd22081::GraphicsCommand command{};
    command.type = falkana::gd22081::GraphicsCommandType::Clear;
    command.args[0] = mask;
    std::lock_guard<std::mutex> lock(rasterMutex_);
    for (std::size_t i = 0; i < 4; ++i) {
        std::uint32_t bits{};
        std::memcpy(&bits, &clearColor_[i], sizeof(bits));
        command.args[i + 1] = bits;
    }
    std::uint32_t depthBits{};
    std::memcpy(&depthBits, &clearDepth_, sizeof(depthBits));
    command.args[5] = depthBits;
    command.args[6] = static_cast<std::uint32_t>(clearStencil_);
    if (!commands_.submit(std::move(command))) setError(0x0505);
}

bool Gd22081GlesAbiBridge::scissorEnabled() const noexcept {
    std::lock_guard<std::mutex> lock(rasterMutex_);
    return scissorEnabled_;
}
void Gd22081GlesAbiBridge::getViewport(int* values) const noexcept {
    if (!values) return;
    std::lock_guard<std::mutex> lock(rasterMutex_);
    std::copy(viewport_, viewport_ + 4, values);
}
void Gd22081GlesAbiBridge::getScissorBox(int* values) const noexcept {
    if (!values) return;
    std::lock_guard<std::mutex> lock(rasterMutex_);
    std::copy(scissor_, scissor_ + 4, values);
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
constexpr unsigned int GL_VIEWPORT_VALUE = 0x0BA2;
constexpr unsigned int GL_SCISSOR_BOX_VALUE = 0x0C10;
constexpr unsigned int GL_SCISSOR_TEST_VALUE = 0x0C11;
constexpr unsigned int GL_UNPACK_ALIGNMENT_VALUE = 0x0CF5;
constexpr unsigned int GL_DEPTH_TEST_VALUE = 0x0B71;
constexpr unsigned int GL_STENCIL_TEST_VALUE = 0x0B90;
constexpr unsigned int GL_BLEND_VALUE = 0x0BE2;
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
    guarded([&] { if (validOutput(count, textures)) Bridge::instance().deleteTextures(count, textures); });
}
void glActiveTexture(unsigned int texture) { guarded([&] { Bridge::instance().textures().activeTexture(texture); }); }
void glBindTexture(unsigned int target, unsigned int texture) { guarded([&] { Bridge::instance().textures().bindTexture(target, texture); }); }
void glTexParameteri(unsigned int target, unsigned int pname, int param) {
    guarded([&] { Bridge::instance().textures().texParameteri(target, pname, param); });
}
void glPixelStorei(unsigned int pname, int param) {
    guarded([&] { Bridge::instance().textures().pixelStorei(pname, param); });
}
void glGenerateMipmap(unsigned int target) {
    guarded([&] { Bridge::instance().textures().generateMipmap(target); });
}
void glTexImage2D(unsigned int target, int level, int internalFormat, int width, int height,
                  int border, unsigned int format, unsigned int type, const void* pixels) {
    guarded([&] {
        auto& bridge = Bridge::instance();
        bridge.textures().texImage2D(target, level, internalFormat, width, height,
                                     border, format, type, pixels);
        if (target == 0x0DE1 && level == 0)
            bridge.refreshTextureAttachments(bridge.textures().boundTexture2D());
    });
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
    case GL_UNPACK_ALIGNMENT_VALUE: *data = b.textures().unpackAlignment(); break;
    case GL_VIEWPORT_VALUE: b.getViewport(data); break;
    case GL_SCISSOR_BOX_VALUE: b.getScissorBox(data); break;
    case 0x8CA6: *data = static_cast<int>(b.boundFramebuffer()); break;
    case 0x8CA7: *data = static_cast<int>(b.boundRenderbuffer()); break;
    case 0x8B8D: *data = static_cast<int>(b.shaderPrograms().currentProgram()); break;
    default: b.setError(0x0500); break;
    }
}
void glGetBooleanv(unsigned int pname, unsigned char* data) {
    if (!data) { Bridge::instance().setError(0x0501); return; }
    auto& b = Bridge::instance();
    switch (pname) {
    case 0x0B72: data[0] = b.depthWriteEnabled() ? 1 : 0; break;
    case 0x0C23: b.getColorWriteMask(data); break;
    case 0x0B71: case 0x0B90: case 0x0BE2:
        data[0] = b.rasterEnabled(pname) ? 1 : 0; break;
    case 0x0C11: data[0] = b.scissorEnabled() ? 1 : 0; break;
    default: b.setError(0x0500); break;
    }
}
void glGetFloatv(unsigned int pname, float* data) {
    if (!data) { Bridge::instance().setError(0x0501); return; }
    auto& b = Bridge::instance();
    switch (pname) {
    case 0x0C22: b.getClearColor(data); break;
    case 0x0B73: data[0] = b.clearDepthValue(); break;
    case 0x0B70: data[0] = 0.f; data[1] = 1.f; break;
    case 0x0B21: data[0] = b.lineWidthValue(); break;
    case 0x846E: data[0] = 1.f; data[1] = 1.f; break;
    case GL_VIEWPORT_VALUE: {
        int viewport[4]{}; b.getViewport(viewport);
        for (int i = 0; i < 4; ++i) data[i] = static_cast<float>(viewport[i]);
        break;
    }
    case GL_SCISSOR_BOX_VALUE: {
        int box[4]{}; b.getScissorBox(box);
        for (int i = 0; i < 4; ++i) data[i] = static_cast<float>(box[i]);
        break;
    }
    default: b.setError(0x0500); break;
    }
}
void glReadPixels(int, int, int width, int height, unsigned int format,
                 unsigned int type, void* pixels) {
    if (width < 0 || height < 0 || (width > 0 && height > 0 && !pixels)) {
        Bridge::instance().setError(0x0501);
        return;
    }
    if ((format != 0x1907 && format != 0x1908 && format != 0x1906 &&
         format != 0x1909 && format != 0x190A) || type != 0x1401) {
        Bridge::instance().setError(0x0500);
        return;
    }
    // Synchronous readback cannot safely block the GLES caller while the
    // Axmol render queue is waiting for that same frame to execute.
    Bridge::instance().setError(0x0502);
}

void glCompressedTexImage2D(unsigned int target, int level, unsigned int internalFormat,
                           int width, int height, int border, int imageSize, const void* data) {
    // ETC1 and ETC2 uploads are validated and copied into Axmol Vulkan texture resources.
    if (target != 0x0DE1) { Bridge::instance().setError(0x0500); return; }
    if (level < 0 || width < 0 || height < 0 || border != 0 || imageSize < 0 ||
        (imageSize > 0 && !data)) { Bridge::instance().setError(0x0501); return; }
    auto& bridge = Bridge::instance();
    bridge.textures().compressedTexImage2D(target, level, internalFormat,
        width, height, border, imageSize, data);
    if (level == 0)
        bridge.refreshTextureAttachments(bridge.textures().boundTexture2D());
}

void glLineWidth(float width) {
    if (width != 1.f) { Bridge::instance().setError(0x0501); return; }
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
    guarded([&] { if (!Bridge::instance().useProgram(program)) Bridge::instance().setError(0x0502); });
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
        auto artifact = Bridge::instance().shaderPrograms().linkedProgramArtifact(program);
        if (!artifact) return -1;
        auto* state = static_cast<ax::ProgramState*>(artifact.get());
        if (!state || !state->getProgram()) return -1;
        return static_cast<int>(state->getUniformLocation(name).location);
    });
}


void glUniform1f(int location, float x) {
    guarded([&] { if (!Bridge::instance().setUniform(location, &x, sizeof(x))) Bridge::instance().setError(0x0502); });
}
void glUniform2f(int location, float x, float y) {
    const float values[2] = {x, y};
    guarded([&] { if (!Bridge::instance().setUniform(location, values, sizeof(values))) Bridge::instance().setError(0x0502); });
}
void glUniform3f(int location, float x, float y, float z) {
    const float values[3] = {x, y, z};
    guarded([&] { if (!Bridge::instance().setUniform(location, values, sizeof(values))) Bridge::instance().setError(0x0502); });
}
void glUniform4f(int location, float x, float y, float z, float w) {
    const float values[4] = {x, y, z, w};
    guarded([&] { if (!Bridge::instance().setUniform(location, values, sizeof(values))) Bridge::instance().setError(0x0502); });
}
void glUniform1fv(int location, int count, const float* value) {
    guarded([&] {
        if (count < 0 || (count > 0 && !value)) { Bridge::instance().setError(0x0501); return; }
        if (static_cast<std::size_t>(count) > std::numeric_limits<std::size_t>::max() / (1u * sizeof(float))) { Bridge::instance().setError(0x0501); return; }
        if (count > 0 && !Bridge::instance().setUniform(location, value, static_cast<std::size_t>(count) * sizeof(float)))
            Bridge::instance().setError(0x0502);
    });
}
void glUniform2fv(int location, int count, const float* value) {
    guarded([&] {
        if (count < 0 || (count > 0 && !value)) { Bridge::instance().setError(0x0501); return; }
        if (static_cast<std::size_t>(count) > std::numeric_limits<std::size_t>::max() / (2u * sizeof(float))) { Bridge::instance().setError(0x0501); return; }
        if (count > 0 && !Bridge::instance().setUniform(location, value, static_cast<std::size_t>(count) * 2u * sizeof(float)))
            Bridge::instance().setError(0x0502);
    });
}
void glUniform3fv(int location, int count, const float* value) {
    guarded([&] {
        if (count < 0 || (count > 0 && !value)) { Bridge::instance().setError(0x0501); return; }
        if (static_cast<std::size_t>(count) > std::numeric_limits<std::size_t>::max() / (3u * sizeof(float))) { Bridge::instance().setError(0x0501); return; }
        if (count > 0 && !Bridge::instance().setUniform(location, value, static_cast<std::size_t>(count) * 3u * sizeof(float)))
            Bridge::instance().setError(0x0502);
    });
}
void glUniform4fv(int location, int count, const float* value) {
    guarded([&] {
        if (count < 0 || (count > 0 && !value)) { Bridge::instance().setError(0x0501); return; }
        if (static_cast<std::size_t>(count) > std::numeric_limits<std::size_t>::max() / (4u * sizeof(float))) { Bridge::instance().setError(0x0501); return; }
        if (count > 0 && !Bridge::instance().setUniform(location, value, static_cast<std::size_t>(count) * 4u * sizeof(float)))
            Bridge::instance().setError(0x0502);
    });
}
void glUniform1i(int location, int x) {
    guarded([&] { if (!Bridge::instance().setUniform(location, &x, sizeof(x))) Bridge::instance().setError(0x0502); });
}
void glUniform2i(int location, int x, int y) {
    const int values[2] = {x, y};
    guarded([&] { if (!Bridge::instance().setUniform(location, values, sizeof(values))) Bridge::instance().setError(0x0502); });
}
void glUniform3i(int location, int x, int y, int z) {
    const int values[3] = {x, y, z};
    guarded([&] { if (!Bridge::instance().setUniform(location, values, sizeof(values))) Bridge::instance().setError(0x0502); });
}
void glUniform4i(int location, int x, int y, int z, int w) {
    const int values[4] = {x, y, z, w};
    guarded([&] { if (!Bridge::instance().setUniform(location, values, sizeof(values))) Bridge::instance().setError(0x0502); });
}
void glUniform1iv(int location, int count, const int* value) {
    guarded([&] {
        if (count < 0 || (count > 0 && !value)) { Bridge::instance().setError(0x0501); return; }
        if (static_cast<std::size_t>(count) > std::numeric_limits<std::size_t>::max() / sizeof(int)) { Bridge::instance().setError(0x0501); return; }
        if (count > 0 && !Bridge::instance().setUniform(location, value, static_cast<std::size_t>(count) * sizeof(int)))
            Bridge::instance().setError(0x0502);
    });
}
void glUniform2iv(int location, int count, const int* value) {
    guarded([&] {
        if (count < 0 || (count > 0 && !value)) { Bridge::instance().setError(0x0501); return; }
        if (static_cast<std::size_t>(count) > std::numeric_limits<std::size_t>::max() / (2u * sizeof(int))) { Bridge::instance().setError(0x0501); return; }
        if (count > 0 && !Bridge::instance().setUniform(location, value, static_cast<std::size_t>(count) * 2u * sizeof(int)))
            Bridge::instance().setError(0x0502);
    });
}
void glUniform3iv(int location, int count, const int* value) {
    guarded([&] {
        if (count < 0 || (count > 0 && !value)) { Bridge::instance().setError(0x0501); return; }
        if (static_cast<std::size_t>(count) > std::numeric_limits<std::size_t>::max() / (3u * sizeof(int))) { Bridge::instance().setError(0x0501); return; }
        if (count > 0 && !Bridge::instance().setUniform(location, value, static_cast<std::size_t>(count) * 3u * sizeof(int)))
            Bridge::instance().setError(0x0502);
    });
}
void glUniform4iv(int location, int count, const int* value) {
    guarded([&] {
        if (count < 0 || (count > 0 && !value)) { Bridge::instance().setError(0x0501); return; }
        if (static_cast<std::size_t>(count) > std::numeric_limits<std::size_t>::max() / (4u * sizeof(int))) { Bridge::instance().setError(0x0501); return; }
        if (count > 0 && !Bridge::instance().setUniform(location, value, static_cast<std::size_t>(count) * 4u * sizeof(int)))
            Bridge::instance().setError(0x0502);
    });
}
void glUniformMatrix3fv(int location, int count, unsigned char transpose, const float* value) {
    guarded([&] {
        if (count < 0 || (count > 0 && !value) || transpose != 0) { Bridge::instance().setError(0x0501); return; }
        if (static_cast<std::size_t>(count) > std::numeric_limits<std::size_t>::max() / (9u * sizeof(float))) { Bridge::instance().setError(0x0501); return; }
        if (count > 0 && !Bridge::instance().setUniform(location, value, static_cast<std::size_t>(count) * 9u * sizeof(float)))
            Bridge::instance().setError(0x0502);
    });
}

void glUniformMatrix4fv(int location, int count, unsigned char transpose, const float* value) {
    guarded([&] {
        if (count < 0 || (count > 0 && !value) || transpose != 0) { Bridge::instance().setError(0x0501); return; }
        if (static_cast<std::size_t>(count) > std::numeric_limits<std::size_t>::max() / (16u * sizeof(float))) { Bridge::instance().setError(0x0501); return; }
        if (count > 0 && !Bridge::instance().setUniform(location, value, static_cast<std::size_t>(count) * 16u * sizeof(float)))
            Bridge::instance().setError(0x0502);
    });
}

void glDrawArrays(unsigned int mode, int first, int count) {
    guarded([&] { if (!Bridge::instance().drawArrays(mode, first, count)) Bridge::instance().setError(0x0502); });
}
void glDrawElements(unsigned int mode, int count, unsigned int type, const void* indices) {
    guarded([&] { if (!Bridge::instance().drawElements(mode, count, type, indices)) Bridge::instance().setError(0x0502); });
}

void glViewport(int x, int y, int width, int height) {
    guarded([&] { Bridge::instance().viewport(x, y, width, height); });
}
void glScissor(int x, int y, int width, int height) {
    guarded([&] { Bridge::instance().scissor(x, y, width, height); });
}
void glEnable(unsigned int capability) {
    if (capability == GL_SCISSOR_TEST_VALUE) { guarded([&] { Bridge::instance().setScissorEnabled(true); }); return; }
    if (capability == GL_DEPTH_TEST_VALUE) { guarded([&] { Bridge::instance().rasterState(0, 1); }); return; }
    if (capability == GL_STENCIL_TEST_VALUE) { guarded([&] { Bridge::instance().rasterState(3, 1); }); return; }
    if (capability == GL_BLEND_VALUE) { guarded([&] { Bridge::instance().rasterState(7, 1); }); return; }
    Bridge::instance().setError(0x0500);
}
void glDisable(unsigned int capability) {
    if (capability == GL_SCISSOR_TEST_VALUE) { guarded([&] { Bridge::instance().setScissorEnabled(false); }); return; }
    if (capability == GL_DEPTH_TEST_VALUE) { guarded([&] { Bridge::instance().rasterState(0, 0); }); return; }
    if (capability == GL_STENCIL_TEST_VALUE) { guarded([&] { Bridge::instance().rasterState(3, 0); }); return; }
    if (capability == GL_BLEND_VALUE) { guarded([&] { Bridge::instance().rasterState(7, 0); }); return; }
    Bridge::instance().setError(0x0500);
}
unsigned char glIsEnabled(unsigned int capability) {
    if (capability == GL_SCISSOR_TEST_VALUE) return Bridge::instance().scissorEnabled() ? 1 : 0;
    if (capability == GL_DEPTH_TEST_VALUE || capability == GL_STENCIL_TEST_VALUE || capability == GL_BLEND_VALUE)
        return Bridge::instance().rasterEnabled(capability) ? 1 : 0;
    Bridge::instance().setError(0x0500); return 0;
}


void glClearColor(float r, float g, float b, float a) {
    guarded([&] { Bridge::instance().setClearColor(r, g, b, a); });
}
void glClearDepthf(float depth) {
    guarded([&] { Bridge::instance().setClearDepth(depth); });
}
void glClearStencil(int stencil) {
    guarded([&] { Bridge::instance().setClearStencil(stencil); });
}
void glClear(unsigned int mask) { guarded([&] { Bridge::instance().clear(mask); }); }
void glDepthFunc(unsigned int func) { if (func < 0x0200u || func > 0x0207u) { Bridge::instance().setError(0x0500); return; } guarded([&] { Bridge::instance().rasterState(1, func); }); }
void glDepthMask(unsigned char flag) { guarded([&] { Bridge::instance().rasterState(2, flag ? 1u : 0u); }); }
void glStencilFunc(unsigned int func, int ref, unsigned int mask) {
    if (func < 0x0200u || func > 0x0207u) { Bridge::instance().setError(0x0500); return; }
    guarded([&] { Bridge::instance().rasterState(4, func, static_cast<std::uint32_t>(ref), mask); });
}
void glStencilMask(unsigned int mask) { guarded([&] { Bridge::instance().rasterState(5, mask); }); }
void glStencilOp(unsigned int fail, unsigned int zfail, unsigned int zpass) {
    const auto valid = [](unsigned int v) { return v == 0x1E00u || v == 0x0000u || v == 0x1E01u || v == 0x150Au || v == 0x1E02u || v == 0x1E03u; };
    const auto known = [](unsigned int v) { return v == 0x1E00u || v == 0x0000u || v == 0x1E01u || v == 0x150Au || v == 0x1E02u || v == 0x1E03u; };
    if (!known(fail) || !known(zfail) || !known(zpass)) { Bridge::instance().setError(0x0500); return; }
    if (!valid(fail) || !valid(zfail) || !valid(zpass)) { Bridge::instance().setError(0x0502); return; }
    guarded([&] { Bridge::instance().rasterState(6, fail, zfail, zpass); });
}



void glGenFramebuffers(int count, unsigned int* framebuffers) {
    guarded([&] { Bridge::instance().genFramebuffers(count, framebuffers); });
}
void glDeleteFramebuffers(int count, const unsigned int* framebuffers) {
    guarded([&] { Bridge::instance().deleteFramebuffers(count, framebuffers); });
}
void glBindFramebuffer(unsigned int target, unsigned int framebuffer) {
    guarded([&] { Bridge::instance().bindFramebuffer(target, framebuffer); });
}
unsigned int glCheckFramebufferStatus(unsigned int target) {
    return guardedValue(0u, [&] { return Bridge::instance().checkFramebufferStatus(target); });
}
void glFramebufferTexture2D(unsigned int target, unsigned int attachment,
                            unsigned int textureTarget, unsigned int texture, int level) {
    guarded([&] { Bridge::instance().framebufferTexture2D(target, attachment, textureTarget, texture, level); });
}
void glGenRenderbuffers(int count, unsigned int* renderbuffers) {
    guarded([&] { Bridge::instance().genRenderbuffers(count, renderbuffers); });
}
void glDeleteRenderbuffers(int count, const unsigned int* renderbuffers) {
    guarded([&] { Bridge::instance().deleteRenderbuffers(count, renderbuffers); });
}
void glBindRenderbuffer(unsigned int target, unsigned int renderbuffer) {
    guarded([&] { Bridge::instance().bindRenderbuffer(target, renderbuffer); });
}
void glRenderbufferStorage(unsigned int target, unsigned int internalFormat, int width, int height) {
    guarded([&] { Bridge::instance().renderbufferStorage(target, internalFormat, width, height); });
}
void glFramebufferRenderbuffer(unsigned int target, unsigned int attachment,
                               unsigned int renderbufferTarget, unsigned int renderbuffer) {
    guarded([&] { Bridge::instance().framebufferRenderbuffer(target, attachment, renderbufferTarget, renderbuffer); });
}

void glBlendFunc(unsigned int source, unsigned int destination) {
    guarded([&] { Bridge::instance().rasterState(8, source, destination, source, destination); });
}
void glBlendFuncSeparate(unsigned int sourceRgb, unsigned int destinationRgb,
                         unsigned int sourceAlpha, unsigned int destinationAlpha) {
    guarded([&] { Bridge::instance().rasterState(8, sourceRgb, destinationRgb, sourceAlpha, destinationAlpha); });
}
void glBlendEquation(unsigned int mode) {
    guarded([&] { Bridge::instance().rasterState(9, mode, mode); });
}
void glBlendEquationSeparate(unsigned int modeRgb, unsigned int modeAlpha) {
    guarded([&] { Bridge::instance().rasterState(9, modeRgb, modeAlpha); });
}
void glColorMask(unsigned char red, unsigned char green, unsigned char blue, unsigned char alpha) {
    guarded([&] { Bridge::instance().rasterState(10, red ? 1u : 0u, green ? 1u : 0u,
                                                  blue ? 1u : 0u, alpha ? 1u : 0u); });
}

void* falkanaGetGlesProcAddress(const char* name) {
    if (!name) return nullptr;
#define FALKANA_GLES_PROC(symbol) if (std::strcmp(name, #symbol) == 0) return reinterpret_cast<void*>(&symbol)
    FALKANA_GLES_PROC(glViewport);
    FALKANA_GLES_PROC(glScissor);
    FALKANA_GLES_PROC(glEnable);
    FALKANA_GLES_PROC(glDisable);
    FALKANA_GLES_PROC(glIsEnabled);
    FALKANA_GLES_PROC(glClearColor);
    FALKANA_GLES_PROC(glClearDepthf);
    FALKANA_GLES_PROC(glClearStencil);
    FALKANA_GLES_PROC(glClear);
    FALKANA_GLES_PROC(glDepthFunc);
    FALKANA_GLES_PROC(glDepthMask);
    FALKANA_GLES_PROC(glStencilFunc);
    FALKANA_GLES_PROC(glStencilMask);
    FALKANA_GLES_PROC(glStencilOp);
    FALKANA_GLES_PROC(glGenFramebuffers);
    FALKANA_GLES_PROC(glDeleteFramebuffers);
    FALKANA_GLES_PROC(glBindFramebuffer);
    FALKANA_GLES_PROC(glCheckFramebufferStatus);
    FALKANA_GLES_PROC(glFramebufferTexture2D);
    FALKANA_GLES_PROC(glGenRenderbuffers);
    FALKANA_GLES_PROC(glDeleteRenderbuffers);
    FALKANA_GLES_PROC(glBindRenderbuffer);
    FALKANA_GLES_PROC(glRenderbufferStorage);
    FALKANA_GLES_PROC(glFramebufferRenderbuffer);
    FALKANA_GLES_PROC(glBlendFunc);
    FALKANA_GLES_PROC(glBlendFuncSeparate);
    FALKANA_GLES_PROC(glBlendEquation);
    FALKANA_GLES_PROC(glBlendEquationSeparate);
    FALKANA_GLES_PROC(glColorMask);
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
    FALKANA_GLES_PROC(glUniform1f);
    FALKANA_GLES_PROC(glUniform2f);
    FALKANA_GLES_PROC(glUniform3f);
    FALKANA_GLES_PROC(glUniform4f);
    FALKANA_GLES_PROC(glUniform1fv);
    FALKANA_GLES_PROC(glUniform2fv);
    FALKANA_GLES_PROC(glUniform3fv);
    FALKANA_GLES_PROC(glUniform4fv);
    FALKANA_GLES_PROC(glUniform1i);
    FALKANA_GLES_PROC(glUniform2i);
    FALKANA_GLES_PROC(glUniform3i);
    FALKANA_GLES_PROC(glUniform4i);
    FALKANA_GLES_PROC(glUniform1iv);
    FALKANA_GLES_PROC(glUniform2iv);
    FALKANA_GLES_PROC(glUniform3iv);
    FALKANA_GLES_PROC(glUniform4iv);
    FALKANA_GLES_PROC(glUniformMatrix3fv);
    FALKANA_GLES_PROC(glUniformMatrix4fv);
    FALKANA_GLES_PROC(glDrawArrays);
    FALKANA_GLES_PROC(glDrawElements);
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
    FALKANA_GLES_PROC(glPixelStorei);
    FALKANA_GLES_PROC(glGenerateMipmap);
    FALKANA_GLES_PROC(glTexImage2D);
    FALKANA_GLES_PROC(glCompressedTexImage2D);
    FALKANA_GLES_PROC(glVertexAttribPointer);
    FALKANA_GLES_PROC(glEnableVertexAttribArray);
    FALKANA_GLES_PROC(glDisableVertexAttribArray);
    FALKANA_GLES_PROC(glGetError);
    FALKANA_GLES_PROC(glGetIntegerv);
    FALKANA_GLES_PROC(glGetBooleanv);
    FALKANA_GLES_PROC(glGetFloatv);
    FALKANA_GLES_PROC(glLineWidth);
    FALKANA_GLES_PROC(glReadPixels);
    FALKANA_GLES_PROC(glGetString);
#undef FALKANA_GLES_PROC
    return nullptr;
}
} // extern "C"
