#include "Gd22081GlVertexInputApi.h"
#include "Gd22081GlBufferApi.h"

#include <atomic>
#include <cstdint>

namespace falkana::gd22081 {
namespace {
std::atomic<Gd22081GlVertexInputApi*> g_vertexApi{nullptr};
std::atomic<Gd22081GlBufferApi*> g_bufferApi{nullptr};
}

bool Gd22081GlVertexInputApi::validType(GlVertexEnum type) const noexcept {
    return type == 0x1400 || type == 0x1401 || type == 0x1402 ||
           type == 0x1403 || type == 0x1406 || type == 0x140C;
}

void Gd22081GlVertexInputApi::setError(GlVertexEnum error) noexcept {
    std::lock_guard<std::mutex> lock(mutex_);
    if (error_ == GL_NO_ERROR_VALUE)
        error_ = error;
}

bool Gd22081GlVertexInputApi::vertexAttribPointer(
    GlVertexUInt index, GlVertexInt size, GlVertexEnum type, bool normalized,
    GlVertexSize stride, const void* pointer, GlVertexUInt arrayBuffer) {
    if (index >= maxAttributes_ || size < 1 || size > 4 || stride < 0) {
        setError(GL_INVALID_VALUE_VALUE);
        return false;
    }
    if (!validType(type)) {
        setError(GL_INVALID_ENUM_VALUE);
        return false;
    }
    // This path is explicitly VBO-backed. Client-side arrays need a staging
    // lifetime/copy contract and are rejected rather than retaining a raw pointer.
    if (arrayBuffer == 0) {
        setError(GL_INVALID_OPERATION_VALUE);
        return false;
    }
    const auto offset = reinterpret_cast<std::uintptr_t>(pointer);
    if (offset > static_cast<std::uintptr_t>(INTPTR_MAX)) {
        setError(GL_INVALID_VALUE_VALUE);
        return false;
    }
    const std::size_t componentBytes =
        (type == 0x1400 || type == 0x1401) ? 1u :
        (type == 0x1402 || type == 0x1403) ? 2u : 4u;
    if (offset % componentBytes != 0 ||
        (stride != 0 && static_cast<std::size_t>(stride) % componentBytes != 0)) {
        setError(GL_INVALID_OPERATION_VALUE);
        return false;
    }

    GraphicsCommand command{};
    command.type = GraphicsCommandType::SetVertexAttribute;
    command.object = arrayBuffer;
    command.format = type;
    command.first = index;
    command.count = static_cast<std::uint32_t>(size);
    command.args[0] = normalized ? 1u : 0u;
    command.args[1] = static_cast<std::uint64_t>(stride);
    command.args[2] = static_cast<std::uint64_t>(offset);
    if (!bridge_.submit(std::move(command))) {
        setError(GL_OUT_OF_MEMORY_VALUE);
        return false;
    }
    return true;
}

bool Gd22081GlVertexInputApi::enableVertexAttribArray(GlVertexUInt index) {
    if (index >= maxAttributes_) {
        setError(GL_INVALID_VALUE_VALUE);
        return false;
    }
    GraphicsCommand command{};
    command.type = GraphicsCommandType::EnableVertexAttribute;
    command.object = index;
    if (!bridge_.submit(std::move(command))) {
        setError(GL_OUT_OF_MEMORY_VALUE);
        return false;
    }
    return true;
}

bool Gd22081GlVertexInputApi::disableVertexAttribArray(GlVertexUInt index) {
    if (index >= maxAttributes_) {
        setError(GL_INVALID_VALUE_VALUE);
        return false;
    }
    GraphicsCommand command{};
    command.type = GraphicsCommandType::DisableVertexAttribute;
    command.object = index;
    if (!bridge_.submit(std::move(command))) {
        setError(GL_OUT_OF_MEMORY_VALUE);
        return false;
    }
    return true;
}

GlVertexEnum Gd22081GlVertexInputApi::getError() {
    std::lock_guard<std::mutex> lock(mutex_);
    const auto result = error_;
    error_ = GL_NO_ERROR_VALUE;
    return result;
}

void installGd22081GlVertexInputApi(Gd22081GlVertexInputApi* api,
                                    Gd22081GlBufferApi* buffers) noexcept {
    g_bufferApi.store(buffers, std::memory_order_release);
    g_vertexApi.store(api, std::memory_order_release);
}
void uninstallGd22081GlVertexInputApi(Gd22081GlVertexInputApi* api) noexcept {
    auto* expected = api;
    if (g_vertexApi.compare_exchange_strong(expected, nullptr,
            std::memory_order_acq_rel, std::memory_order_acquire))
        g_bufferApi.store(nullptr, std::memory_order_release);
}
GlVertexEnum takeGd22081GlVertexInputError() noexcept {
    auto* api = g_vertexApi.load(std::memory_order_acquire);
    return api ? api->getError() : 0;
}
} // namespace falkana::gd22081

extern "C" {
void glVertexAttribPointer(falkana::gd22081::GlVertexUInt index,
                           falkana::gd22081::GlVertexInt size,
                           falkana::gd22081::GlVertexEnum type,
                           unsigned char normalized,
                           falkana::gd22081::GlVertexSize stride,
                           const void* pointer) {
    auto* api = falkana::gd22081::g_vertexApi.load(std::memory_order_acquire);
    auto* buffers = falkana::gd22081::g_bufferApi.load(std::memory_order_acquire);
    if (api && buffers)
        (void)api->vertexAttribPointer(index, size, type, normalized != 0, stride,
            pointer, buffers->boundBuffer(falkana::gd22081::GL_ARRAY_BUFFER_VALUE));
}
void glEnableVertexAttribArray(falkana::gd22081::GlVertexUInt index) {
    if (auto* api = falkana::gd22081::g_vertexApi.load(std::memory_order_acquire))
        (void)api->enableVertexAttribArray(index);
}
void glDisableVertexAttribArray(falkana::gd22081::GlVertexUInt index) {
    if (auto* api = falkana::gd22081::g_vertexApi.load(std::memory_order_acquire))
        (void)api->disableVertexAttribArray(index);
}
}
