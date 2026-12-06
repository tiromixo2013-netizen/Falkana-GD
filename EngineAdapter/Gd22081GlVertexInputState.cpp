#include "Gd22081GlVertexInputState.h"

#include <new>

namespace falkana::engine {

bool Gd22081GlVertexInputState::setPointer(
    std::uint32_t index, std::uint32_t bufferName,
    std::uint32_t componentCount, std::uint32_t componentType,
    bool normalized, std::uint32_t stride, std::size_t byteOffset) {
    if (index >= maxAttributes_ || bufferName == 0 ||
        componentCount < 1 || componentCount > 4)
        return false;
    if (componentType != 0x1400 && componentType != 0x1401 &&
        componentType != 0x1402 && componentType != 0x1403 &&
        componentType != 0x1406)
        return false;
    const std::size_t componentBytes =
        (componentType == 0x1400 || componentType == 0x1401) ? 1u :
        (componentType == 0x1402 || componentType == 0x1403) ? 2u : 4u;
    if (byteOffset % componentBytes != 0 ||
        (stride != 0 && stride % componentBytes != 0))
        return false;

    try {
        std::lock_guard<std::mutex> lock(mutex_);
        auto& state = attributes_[index];
        const bool wasEnabled = state.enabled;
        state = {bufferName, componentCount, componentType, normalized,
                 stride, byteOffset, wasEnabled, true};
        return true;
    } catch (const std::bad_alloc&) {
        return false;
    }
}

bool Gd22081GlVertexInputState::setEnabled(std::uint32_t index, bool enabled) {
    if (index >= maxAttributes_)
        return false;
    try {
        std::lock_guard<std::mutex> lock(mutex_);
        attributes_[index].enabled = enabled;
        return true;
    } catch (const std::bad_alloc&) {
        return false;
    }
}

void Gd22081GlVertexInputState::detachBuffer(std::uint32_t bufferName) {
    if (bufferName == 0)
        return;
    std::lock_guard<std::mutex> lock(mutex_);
    for (auto& [index, state] : attributes_) {
        if (state.bufferName == bufferName) {
            state.bufferName = 0;
            state.enabled = false;
            state.configured = false;
        }
    }
}

void Gd22081GlVertexInputState::clear() noexcept {
    std::lock_guard<std::mutex> lock(mutex_);
    attributes_.clear();
}

bool Gd22081GlVertexInputState::get(
    std::uint32_t index, Gd22081VertexAttributeState& out) const {
    std::lock_guard<std::mutex> lock(mutex_);
    const auto it = attributes_.find(index);
    if (it == attributes_.end())
        return false;
    out = it->second;
    return true;
}

std::size_t Gd22081GlVertexInputState::configuredCount() const {
    std::lock_guard<std::mutex> lock(mutex_);
    std::size_t count = 0;
    for (const auto& [index, state] : attributes_)
        if (state.configured)
            ++count;
    return count;
}

} // namespace falkana::engine
