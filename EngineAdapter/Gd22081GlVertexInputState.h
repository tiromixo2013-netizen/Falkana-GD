#pragma once

#include <cstddef>
#include <cstdint>
#include <mutex>
#include <unordered_map>

namespace falkana::engine {

struct Gd22081VertexAttributeState {
    std::uint32_t bufferName{0};
    std::uint32_t componentCount{0};
    std::uint32_t componentType{0};
    bool normalized{false};
    std::uint32_t stride{0};
    std::size_t byteOffset{0};
    bool enabled{false};
    bool configured{false};
};

// CPU-side GLES vertex-array state. It is deliberately independent of Axmol
// so the exact GL attribute semantics can be validated before a reflected
// Vulkan VertexLayout is materialized for a linked program.
class Gd22081GlVertexInputState final {
public:
    explicit Gd22081GlVertexInputState(std::uint32_t maxAttributes = 16)
        : maxAttributes_(maxAttributes) {}

    bool setPointer(std::uint32_t index, std::uint32_t bufferName,
                    std::uint32_t componentCount, std::uint32_t componentType,
                    bool normalized, std::uint32_t stride,
                    std::size_t byteOffset);
    bool setEnabled(std::uint32_t index, bool enabled);
    void detachBuffer(std::uint32_t bufferName);
    void clear() noexcept;

    bool get(std::uint32_t index, Gd22081VertexAttributeState& out) const;
    std::size_t configuredCount() const;
    std::uint32_t maxAttributes() const noexcept { return maxAttributes_; }

private:
    const std::uint32_t maxAttributes_;
    mutable std::mutex mutex_;
    std::unordered_map<std::uint32_t, Gd22081VertexAttributeState> attributes_;
};

} // namespace falkana::engine
