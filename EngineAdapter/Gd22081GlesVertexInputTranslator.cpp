#include "Gd22081GlesVertexInputTranslator.h"

#include <new>
#include <utility>

namespace falkana::gd22081 {

Gd22081GlesVertexInputTranslator::Gd22081GlesVertexInputTranslator(
    GraphicsCommandBridge& bridge, GlObjectNameRegistry& names,
    std::uint32_t maxAttributes)
    : bridge_(bridge), names_(names),
      maxAttributes_(maxAttributes < MinimumVertexAttributes
          ? MinimumVertexAttributes : (maxAttributes > 32 ? 32 : maxAttributes)) {}

std::size_t Gd22081GlesVertexInputTranslator::typeSize(std::uint32_t type) noexcept {
    switch (type) {
    case Byte:
    case UnsignedByte: return 1;
    case Short:
    case UnsignedShort: return 2;
    case Float:
    case Fixed: return 4;
    default: return 0;
    }
}

void Gd22081GlesVertexInputTranslator::setError(std::uint32_t error) noexcept {
    if (error_ == NoError)
        error_ = error;
}

void Gd22081GlesVertexInputTranslator::vertexAttribPointer(
    std::uint32_t index, std::int32_t size, std::uint32_t type,
    bool normalized, std::int32_t stride, std::uint32_t arrayBuffer,
    std::size_t byteOffset) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (index >= maxAttributes_ || size < 1 || size > 4 || stride < 0 ||
        static_cast<std::uint32_t>(stride) > MaximumStride) {
        setError(InvalidValue);
        return;
    }
    const auto scalarSize = typeSize(type);
    if (scalarSize == 0) {
        setError(InvalidEnum);
        return;
    }
    if (arrayBuffer == 0 || !names_.contains(GlObjectNamespace::Buffer, arrayBuffer)) {
        setError(InvalidOperation);
        return;
    }
    if ((byteOffset % scalarSize) != 0 ||
        (stride != 0 && (static_cast<std::uint32_t>(stride) % scalarSize) != 0)) {
        setError(InvalidOperation);
        return;
    }

    GraphicsCommand command{};
    command.type = GraphicsCommandType::SetVertexAttribute;
    command.object = arrayBuffer;
    command.format = type;
    command.count = static_cast<std::uint32_t>(size);
    command.first = index;
    command.args[0] = normalized ? 1u : 0u;
    command.args[1] = static_cast<std::uint32_t>(stride);
    command.args[2] = byteOffset;
    if (!bridge_.submit(std::move(command))) {
        setError(OutOfMemory);
        return;
    }

    auto& state = attributes_[index];
    state.buffer = arrayBuffer;
    state.size = static_cast<std::uint32_t>(size);
    state.type = type;
    state.normalized = normalized;
    state.stride = static_cast<std::uint32_t>(stride);
    state.byteOffset = byteOffset;
    state.defined = true;
}

void Gd22081GlesVertexInputTranslator::enableVertexAttribArray(std::uint32_t index) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (index >= maxAttributes_) {
        setError(InvalidValue);
        return;
    }
    GraphicsCommand command{};
    command.type = GraphicsCommandType::EnableVertexAttribute;
    command.first = index;
    if (!bridge_.submit(std::move(command))) {
        setError(OutOfMemory);
        return;
    }
    try {
        attributes_[index].enabled = true;
    } catch (const std::bad_alloc&) {
        // The command is already queued; preserve a consistent state by
        // reporting OOM and leave the command pending for diagnostics/recovery.
        setError(OutOfMemory);
    }
}

void Gd22081GlesVertexInputTranslator::disableVertexAttribArray(std::uint32_t index) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (index >= maxAttributes_) {
        setError(InvalidValue);
        return;
    }
    GraphicsCommand command{};
    command.type = GraphicsCommandType::DisableVertexAttribute;
    command.first = index;
    if (!bridge_.submit(std::move(command))) {
        setError(OutOfMemory);
        return;
    }
    try {
        attributes_[index].enabled = false;
    } catch (const std::bad_alloc&) {
        setError(OutOfMemory);
    }
}

std::uint32_t Gd22081GlesVertexInputTranslator::getError() noexcept {
    std::lock_guard<std::mutex> lock(mutex_);
    const auto result = error_;
    error_ = NoError;
    return result;
}

Gd22081GlesVertexInputTranslator::AttributeState
Gd22081GlesVertexInputTranslator::attribute(std::uint32_t index) const noexcept {
    std::lock_guard<std::mutex> lock(mutex_);
    const auto it = attributes_.find(index);
    return it == attributes_.end() ? AttributeState{} : it->second;
}

} // namespace falkana::gd22081
