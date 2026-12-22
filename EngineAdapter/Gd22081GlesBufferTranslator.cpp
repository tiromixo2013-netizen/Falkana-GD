#include "Gd22081GlesBufferTranslator.h"

#include <cstring>
#include <limits>
#include <new>
#include <vector>

namespace falkana::gd22081 {

bool Gd22081GlesBufferTranslator::validTarget(std::uint32_t target) noexcept {
    return target == ArrayBuffer || target == ElementArrayBuffer;
}

bool Gd22081GlesBufferTranslator::validUsage(std::uint32_t usage) noexcept {
    return usage == StaticDraw || usage == DynamicDraw || usage == StreamDraw;
}

Gd22081GlesBufferTranslator::Name&
Gd22081GlesBufferTranslator::bindingFor(std::uint32_t target) noexcept {
    return target == ArrayBuffer ? arrayBuffer_ : elementBuffer_;
}

const Gd22081GlesBufferTranslator::Name&
Gd22081GlesBufferTranslator::bindingFor(std::uint32_t target) const noexcept {
    return target == ArrayBuffer ? arrayBuffer_ : elementBuffer_;
}

void Gd22081GlesBufferTranslator::setError(std::uint32_t error) noexcept {
    if (error_ == NoError)
        error_ = error;
}

void Gd22081GlesBufferTranslator::genBuffers(std::int32_t count, Name* output) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (count < 0 || (count > 0 && !output)) {
        setError(InvalidValue);
        return;
    }
    if (count == 0)
        return;

    std::vector<Name> generated;
    if (!names_.generate(GlObjectNamespace::Buffer,
                         static_cast<std::size_t>(count), generated)) {
        setError(OutOfMemory);
        return;
    }
    for (std::size_t i = 0; i < generated.size(); ++i)
        output[i] = generated[i];
}

void Gd22081GlesBufferTranslator::deleteBuffers(std::int32_t count,
                                                 const Name* buffers) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (count < 0 || (count > 0 && !buffers)) {
        setError(InvalidValue);
        return;
    }

    for (std::int32_t i = 0; i < count; ++i) {
        const Name name = buffers[i];
        if (name == 0)
            continue;

        const auto state = buffers_.find(name);
        if (state != buffers_.end() && state->second.allocated) {
            GraphicsCommand command{};
            command.type = GraphicsCommandType::DeleteBuffer;
            command.object = name;
            if (!bridge_.submit(std::move(command))) {
                setError(OutOfMemory);
                return;
            }
        }
        buffers_.erase(name);
        names_.erase(GlObjectNamespace::Buffer, name);
        if (arrayBuffer_ == name)
            arrayBuffer_ = 0;
        if (elementBuffer_ == name)
            elementBuffer_ = 0;
    }
}

void Gd22081GlesBufferTranslator::bindBuffer(std::uint32_t target, Name buffer) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (!validTarget(target)) {
        setError(InvalidEnum);
        return;
    }
    // GLES 2 requires non-zero names to originate from glGenBuffers.
    // glGenBuffers reserves a name; the first bind creates its logical object.
    if (buffer != 0 && !names_.contains(GlObjectNamespace::Buffer, buffer)) {
        setError(InvalidOperation);
        return;
    }

    if (buffer != 0)
        buffers_.try_emplace(buffer);
    bindingFor(target) = buffer;

    // Binding is recorded in the translator. The Vulkan bind is emitted only
    // after storage exists, because GLES permits binding a name before data.
    const auto it = buffers_.find(buffer);
    if (buffer != 0 && it != buffers_.end() && it->second.allocated) {
        GraphicsCommand command{};
        command.type = target == ArrayBuffer
            ? GraphicsCommandType::BindArrayBuffer
            : GraphicsCommandType::BindElementBuffer;
        command.object = buffer;
        if (!bridge_.submit(std::move(command)))
            setError(OutOfMemory);
    } else if (buffer == 0) {
        GraphicsCommand command{};
        command.type = target == ArrayBuffer
            ? GraphicsCommandType::BindArrayBuffer
            : GraphicsCommandType::BindElementBuffer;
        command.object = 0;
        if (!bridge_.submit(std::move(command)))
            setError(OutOfMemory);
    }
}

bool Gd22081GlesBufferTranslator::submitBufferAllocation(
    Name name, std::size_t size, std::uint32_t target,
    std::uint32_t usage, const void* data) {
    GraphicsCommand create{};
    create.type = GraphicsCommandType::CreateBuffer;
    create.object = name;
    create.target = target;
    create.args[0] = size;
    create.args[1] = usage;

    if (data && size != 0) {
        try {
            create.payload.resize(size);
        } catch (const std::bad_alloc&) {
            setError(OutOfMemory);
            return false;
        }
        std::memcpy(create.payload.data(), data, size);
    }

    GraphicsCommand bind{};
    bind.type = target == ArrayBuffer
        ? GraphicsCommandType::BindArrayBuffer
        : GraphicsCommandType::BindElementBuffer;
    bind.object = name;

    std::vector<GraphicsCommand> batch;
    try {
        batch.reserve(2);
        batch.emplace_back(std::move(create));
        batch.emplace_back(std::move(bind));
    } catch (const std::bad_alloc&) {
        setError(OutOfMemory);
        return false;
    }
    if (!bridge_.submitBatch(std::move(batch))) {
        setError(OutOfMemory);
        return false;
    }
    return true;
}

void Gd22081GlesBufferTranslator::bufferData(std::uint32_t target,
                                              std::ptrdiff_t size,
                                              const void* data,
                                              std::uint32_t usage) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (!validTarget(target)) {
        setError(InvalidEnum);
        return;
    }
    if (size < 0 || static_cast<std::uint64_t>(size) > MaxBufferBytes) {
        setError(InvalidValue);
        return;
    }
    if (!validUsage(usage)) {
        setError(InvalidEnum);
        return;
    }
    const Name name = bindingFor(target);
    if (name == 0) {
        setError(InvalidOperation);
        return;
    }

    auto& state = buffers_[name];
    const auto byteSize = static_cast<std::size_t>(size);
    if (byteSize == 0) {
        if (state.allocated) {
            GraphicsCommand remove{};
            remove.type = GraphicsCommandType::DeleteBuffer;
            remove.object = name;
            if (!bridge_.submit(std::move(remove))) {
                setError(OutOfMemory);
                return;
            }
        }
        state.size = 0;
        state.usage = usage;
        state.allocated = false;
        return;
    }

    if (!submitBufferAllocation(name, byteSize, target, usage, data))
        return;
    state.size = byteSize;
    state.usage = usage;
    state.allocated = true;
}

void Gd22081GlesBufferTranslator::bufferSubData(std::uint32_t target,
                                                 std::ptrdiff_t offset,
                                                 std::ptrdiff_t size,
                                                 const void* data) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (!validTarget(target)) {
        setError(InvalidEnum);
        return;
    }
    if (offset < 0 || size < 0 ||
        static_cast<std::uint64_t>(offset) > MaxBufferBytes ||
        static_cast<std::uint64_t>(size) > MaxBufferBytes) {
        setError(InvalidValue);
        return;
    }
    const Name name = bindingFor(target);
    const auto it = buffers_.find(name);
    if (name == 0 || it == buffers_.end() || !it->second.allocated) {
        setError(InvalidOperation);
        return;
    }
    const auto byteOffset = static_cast<std::size_t>(offset);
    const auto byteSize = static_cast<std::size_t>(size);
    if (byteOffset > it->second.size || byteSize > it->second.size - byteOffset) {
        setError(InvalidValue);
        return;
    }
    if (byteSize == 0)
        return;
    if (!data) {
        setError(InvalidValue);
        return;
    }

    GraphicsCommand update{};
    update.type = GraphicsCommandType::UploadBuffer;
    update.object = name;
    update.byteOffset = byteOffset;
    update.args[0] = 0;
    try {
        update.payload.resize(byteSize);
    } catch (const std::bad_alloc&) {
        setError(OutOfMemory);
        return;
    }
    std::memcpy(update.payload.data(), data, byteSize);
    if (!bridge_.submit(std::move(update)))
        setError(OutOfMemory);
}

std::uint32_t Gd22081GlesBufferTranslator::getError() noexcept {
    std::lock_guard<std::mutex> lock(mutex_);
    const auto result = error_;
    error_ = NoError;
    return result;
}

Gd22081GlesBufferTranslator::Name
Gd22081GlesBufferTranslator::boundArrayBuffer() const noexcept {
    std::lock_guard<std::mutex> lock(mutex_);
    return arrayBuffer_;
}

Gd22081GlesBufferTranslator::Name
Gd22081GlesBufferTranslator::boundElementBuffer() const noexcept {
    std::lock_guard<std::mutex> lock(mutex_);
    return elementBuffer_;
}

} // namespace falkana::gd22081
