#include "Gd22081GlBufferApi.h"

#include <atomic>
#include <cstring>
#include <limits>
#include <new>
#include <stdexcept>
#include <utility>

namespace falkana::gd22081 {
std::uint32_t takeGd22081GlDrawError() noexcept;
std::uint32_t takeGd22081GlVertexInputError() noexcept;
namespace {
std::atomic<Gd22081GlBufferApi*> g_currentApi{nullptr};
}

bool Gd22081GlBufferApi::validTarget(GlEnum target) noexcept {
    return target == GL_ARRAY_BUFFER_VALUE || target == GL_ELEMENT_ARRAY_BUFFER_VALUE;
}

bool Gd22081GlBufferApi::validUsage(GlEnum usage) noexcept {
    return usage == GL_STATIC_DRAW_VALUE ||
           usage == GL_DYNAMIC_DRAW_VALUE ||
           usage == GL_STREAM_DRAW_VALUE;
}

GlUInt& Gd22081GlBufferApi::bindingFor(GlEnum target) {
    return target == GL_ARRAY_BUFFER_VALUE ? arrayBinding_ : elementBinding_;
}

const GlUInt& Gd22081GlBufferApi::bindingFor(GlEnum target) const {
    return target == GL_ARRAY_BUFFER_VALUE ? arrayBinding_ : elementBinding_;
}

void Gd22081GlBufferApi::setError(GlEnum error) noexcept {
    if (error_ == GL_NO_ERROR_VALUE)
        error_ = error;
}

void Gd22081GlBufferApi::genBuffers(GlInt count, GlUInt* output) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (count < 0 || (count > 0 && output == nullptr)) {
        setError(GL_INVALID_VALUE_VALUE);
        return;
    }
    if (count == 0)
        return;

    std::vector<GlUInt> generated;
    try {
        if (!names_.generate(GlObjectNamespace::Buffer,
                             static_cast<std::size_t>(count), generated)) {
            setError(GL_OUT_OF_MEMORY_VALUE);
            return;
        }
        std::memcpy(output, generated.data(), generated.size() * sizeof(GlUInt));
    } catch (const std::bad_alloc&) {
        setError(GL_OUT_OF_MEMORY_VALUE);
    } catch (const std::length_error&) {
        setError(GL_OUT_OF_MEMORY_VALUE);
    }
}

void Gd22081GlBufferApi::deleteBuffers(GlInt count, const GlUInt* input) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (count < 0 || (count > 0 && input == nullptr)) {
        setError(GL_INVALID_VALUE_VALUE);
        return;
    }

    for (GlInt i = 0; i < count; ++i) {
        const GlUInt name = input[i];
        if (name == 0 || !names_.contains(GlObjectNamespace::Buffer, name))
            continue;

        for (const GlEnum target : {GL_ARRAY_BUFFER_VALUE, GL_ELEMENT_ARRAY_BUFFER_VALUE}) {
            GraphicsCommand command{};
            command.type = GraphicsCommandType::DeleteBuffer;
            command.object = name;
            command.target = target;
            if (!bridge_.submit(std::move(command)))
                setError(GL_OUT_OF_MEMORY_VALUE);
        }
        if (arrayBinding_ == name)
            arrayBinding_ = 0;
        if (elementBinding_ == name)
            elementBinding_ = 0;
        buffers_.erase(name);
        names_.erase(GlObjectNamespace::Buffer, name);
    }
}

void Gd22081GlBufferApi::bindBuffer(GlEnum target, GlUInt name) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (!validTarget(target)) {
        setError(GL_INVALID_ENUM_VALUE);
        return;
    }
    if (name == 0) {
        bindingFor(target) = 0;
        GraphicsCommand command{};
        command.type = target == GL_ARRAY_BUFFER_VALUE
            ? GraphicsCommandType::BindArrayBuffer
            : GraphicsCommandType::BindElementBuffer;
        command.object = 0;
        if (!bridge_.submit(std::move(command)))
            setError(GL_OUT_OF_MEMORY_VALUE);
        return;
    }
    if (!names_.contains(GlObjectNamespace::Buffer, name)) {
        setError(GL_INVALID_OPERATION_VALUE);
        return;
    }

    auto it = buffers_.find(name);
    if (it == buffers_.end()) {
        try {
            it = buffers_.emplace(name, BufferRecord{}).first;
        } catch (const std::bad_alloc&) {
            setError(GL_OUT_OF_MEMORY_VALUE);
            return;
        }
    }
    const bool newlyUsedTarget = target == GL_ARRAY_BUFFER_VALUE
        ? !it->second.arrayTargetUsed : !it->second.elementTargetUsed;
    if (target == GL_ARRAY_BUFFER_VALUE)
        it->second.arrayTargetUsed = true;
    else
        it->second.elementTargetUsed = true;
    bindingFor(target) = name;

    GraphicsCommand command{};
    command.type = target == GL_ARRAY_BUFFER_VALUE
        ? GraphicsCommandType::BindArrayBuffer
        : GraphicsCommandType::BindElementBuffer;
    command.object = name;
    if (!bridge_.submit(std::move(command))) {
        setError(GL_OUT_OF_MEMORY_VALUE);
        return;
    }
    // A GL buffer may be bound to both targets. Materialize the newly-needed
    // RHI view from the canonical shadow without changing the logical GL store.
    if (newlyUsedTarget && it->second.hasStorage &&
        !submitStorage(name, it->second, false))
        setError(GL_OUT_OF_MEMORY_VALUE);
}

bool Gd22081GlBufferApi::submitStorage(
    GlUInt name, BufferRecord& record, bool firstAllocation) {
    const auto submitTarget = [&](GlEnum target) {
        GraphicsCommand command{};
        command.object = name;
        command.target = target;
        try {
            command.payload = record.shadow;
        } catch (const std::bad_alloc&) {
            return false;
        }
        if (firstAllocation) {
            command.type = GraphicsCommandType::CreateBuffer;
            command.args[0] = record.shadow.size();
            command.args[1] = record.usage;
        } else {
            command.type = GraphicsCommandType::UploadBuffer;
            command.args[0] = 1;
            command.args[1] = record.shadow.size();
            command.args[2] = record.usage;
        }
        return bridge_.submit(std::move(command));
    };

    if (record.arrayTargetUsed && !submitTarget(GL_ARRAY_BUFFER_VALUE))
        return false;
    if (record.elementTargetUsed && !submitTarget(GL_ELEMENT_ARRAY_BUFFER_VALUE))
        return false;
    return record.arrayTargetUsed || record.elementTargetUsed;
}

void Gd22081GlBufferApi::bufferData(
    GlEnum target, GlSize size, const void* data, GlEnum usage) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (!validTarget(target) || !validUsage(usage)) {
        setError(GL_INVALID_ENUM_VALUE);
        return;
    }
    if (size < 0) {
        setError(GL_INVALID_VALUE_VALUE);
        return;
    }
    const GlUInt name = bindingFor(target);
    if (name == 0) {
        setError(GL_INVALID_OPERATION_VALUE);
        return;
    }

    auto it = buffers_.find(name);
    if (it == buffers_.end()) {
        setError(GL_INVALID_OPERATION_VALUE);
        return;
    }

    const auto unsignedSize = static_cast<std::uint64_t>(size);
    if (unsignedSize > static_cast<std::uint64_t>(it->second.shadow.max_size())) {
        setError(GL_OUT_OF_MEMORY_VALUE);
        return;
    }

    try {
        std::vector<std::byte> replacement(static_cast<std::size_t>(size));
        if (data != nullptr && size > 0)
            std::memcpy(replacement.data(), data, static_cast<std::size_t>(size));
        it->second.shadow.swap(replacement);
    } catch (const std::bad_alloc&) {
        setError(GL_OUT_OF_MEMORY_VALUE);
        return;
    } catch (const std::length_error&) {
        setError(GL_OUT_OF_MEMORY_VALUE);
        return;
    }

    it->second.usage = usage;
    if (size == 0) {
        if (it->second.hasStorage) {
            const auto clearTarget = [&](GlEnum clearTarget) {
                GraphicsCommand command{};
                command.type = GraphicsCommandType::DeleteBuffer;
                command.object = name;
                command.target = clearTarget;
                if (!bridge_.submit(std::move(command)))
                    return false;
                // Orphaning storage preserves every current GL binding.
                const bool stillBound = bindingFor(clearTarget) == name;
                if (stillBound) {
                    GraphicsCommand rebind{};
                    rebind.type = clearTarget == GL_ARRAY_BUFFER_VALUE
                        ? GraphicsCommandType::BindArrayBuffer
                        : GraphicsCommandType::BindElementBuffer;
                    rebind.object = name;
                    if (!bridge_.submit(std::move(rebind)))
                        return false;
                }
                return true;
            };
            if ((it->second.arrayTargetUsed && !clearTarget(GL_ARRAY_BUFFER_VALUE)) ||
                (it->second.elementTargetUsed && !clearTarget(GL_ELEMENT_ARRAY_BUFFER_VALUE))) {
                setError(GL_OUT_OF_MEMORY_VALUE);
                return;
            }
        }
        it->second.hasStorage = false;
        return;
    }

    const bool firstAllocation = !it->second.hasStorage;
    if (!submitStorage(name, it->second, firstAllocation)) {
        setError(GL_OUT_OF_MEMORY_VALUE);
        return;
    }
    it->second.hasStorage = true;
}

void Gd22081GlBufferApi::bufferSubData(
    GlEnum target, GlSize offset, GlSize size, const void* data) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (!validTarget(target)) {
        setError(GL_INVALID_ENUM_VALUE);
        return;
    }
    if (offset < 0 || size < 0) {
        setError(GL_INVALID_VALUE_VALUE);
        return;
    }
    const GlUInt name = bindingFor(target);
    if (name == 0) {
        setError(GL_INVALID_OPERATION_VALUE);
        return;
    }
    auto it = buffers_.find(name);
    if (it == buffers_.end() || !it->second.hasStorage) {
        setError(GL_INVALID_OPERATION_VALUE);
        return;
    }
    const auto begin = static_cast<std::uint64_t>(offset);
    const auto bytes = static_cast<std::uint64_t>(size);
    const auto total = static_cast<std::uint64_t>(it->second.shadow.size());
    if (begin > total || bytes > total - begin) {
        setError(GL_INVALID_VALUE_VALUE);
        return;
    }
    if (size == 0)
        return;
    if (data == nullptr) {
        setError(GL_INVALID_VALUE_VALUE);
        return;
    }

    try {
        std::memcpy(it->second.shadow.data() + static_cast<std::size_t>(begin),
                    data, static_cast<std::size_t>(bytes));
        // Axmol DYNAMIC buffers have per-frame backing stores. A complete
        // shadow snapshot initializes each replacement consistently; this
        // favors GL persistence correctness over allocation cost until a
        // multi-frame device test proves a safe in-place update strategy.
        if (!submitStorage(name, it->second, false))
            setError(GL_OUT_OF_MEMORY_VALUE);
    } catch (const std::bad_alloc&) {
        setError(GL_OUT_OF_MEMORY_VALUE);
    }
}

GlEnum Gd22081GlBufferApi::getError() {
    std::lock_guard<std::mutex> lock(mutex_);
    const GlEnum result = error_;
    error_ = GL_NO_ERROR_VALUE;
    if (result != GL_NO_ERROR_VALUE)
        return result;
    const auto drawError = takeGd22081GlDrawError();
    return drawError != GL_NO_ERROR_VALUE ? drawError : takeGd22081GlVertexInputError();
}

std::size_t Gd22081GlBufferApi::bufferObjectCount() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return buffers_.size();
}

GlUInt Gd22081GlBufferApi::boundBuffer(GlEnum target) const {
    std::lock_guard<std::mutex> lock(mutex_);
    if (!validTarget(target))
        return 0;
    return bindingFor(target);
}

void installGd22081GlBufferApi(Gd22081GlBufferApi* api) noexcept {
    g_currentApi.store(api, std::memory_order_release);
}

void uninstallGd22081GlBufferApi(Gd22081GlBufferApi* api) noexcept {
    auto* expected = api;
    (void)g_currentApi.compare_exchange_strong(
        expected, nullptr, std::memory_order_acq_rel, std::memory_order_acquire);
}

} // namespace falkana::gd22081

extern "C" {

void glGenBuffers(falkana::gd22081::GlInt count,
                  falkana::gd22081::GlUInt* buffers) {
    if (auto* api = falkana::gd22081::g_currentApi.load(std::memory_order_acquire))
        api->genBuffers(count, buffers);
}

void glDeleteBuffers(falkana::gd22081::GlInt count,
                     const falkana::gd22081::GlUInt* buffers) {
    if (auto* api = falkana::gd22081::g_currentApi.load(std::memory_order_acquire))
        api->deleteBuffers(count, buffers);
}

void glBindBuffer(falkana::gd22081::GlEnum target,
                  falkana::gd22081::GlUInt buffer) {
    if (auto* api = falkana::gd22081::g_currentApi.load(std::memory_order_acquire))
        api->bindBuffer(target, buffer);
}

void glBufferData(falkana::gd22081::GlEnum target,
                  falkana::gd22081::GlSize size,
                  const void* data,
                  falkana::gd22081::GlEnum usage) {
    if (auto* api = falkana::gd22081::g_currentApi.load(std::memory_order_acquire))
        api->bufferData(target, size, data, usage);
}

void glBufferSubData(falkana::gd22081::GlEnum target,
                     falkana::gd22081::GlSize offset,
                     falkana::gd22081::GlSize size,
                     const void* data) {
    if (auto* api = falkana::gd22081::g_currentApi.load(std::memory_order_acquire))
        api->bufferSubData(target, offset, size, data);
}

falkana::gd22081::GlEnum glGetError() {
    if (auto* api = falkana::gd22081::g_currentApi.load(std::memory_order_acquire))
        return api->getError();
    return falkana::gd22081::GL_NO_ERROR_VALUE;
}

} // extern "C"
