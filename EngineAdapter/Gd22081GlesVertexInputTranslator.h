#pragma once

#include "Gd22081GlObjectNameRegistry.h"
#include "Gd22081GraphicsCommandBridge.h"

#include <cstddef>
#include <cstdint>
#include <mutex>
#include <unordered_map>

namespace falkana::gd22081 {

// GLES 2 vertex-array state translated into ordered Falkana commands.
// The caller supplies the current GL_ARRAY_BUFFER binding and byte offset;
// raw client-memory arrays are intentionally rejected by this VBO-only slice.
class Gd22081GlesVertexInputTranslator final {
public:
    static constexpr std::uint32_t Float = 0x1406;
    static constexpr std::uint32_t Byte = 0x1400;
    static constexpr std::uint32_t UnsignedByte = 0x1401;
    static constexpr std::uint32_t Short = 0x1402;
    static constexpr std::uint32_t UnsignedShort = 0x1403;
    static constexpr std::uint32_t Fixed = 0x140C;

    static constexpr std::uint32_t NoError = 0;
    static constexpr std::uint32_t InvalidEnum = 0x0500;
    static constexpr std::uint32_t InvalidValue = 0x0501;
    static constexpr std::uint32_t InvalidOperation = 0x0502;
    static constexpr std::uint32_t OutOfMemory = 0x0505;

    static constexpr std::uint32_t MinimumVertexAttributes = 8;
    static constexpr std::uint32_t MaximumStride = 255;

    Gd22081GlesVertexInputTranslator(GraphicsCommandBridge& bridge,
                                     GlObjectNameRegistry& names,
                                     std::uint32_t maxAttributes = MinimumVertexAttributes);

    void vertexAttribPointer(std::uint32_t index, std::int32_t size,
                             std::uint32_t type, bool normalized,
                             std::int32_t stride, std::uint32_t arrayBuffer,
                             std::size_t byteOffset);
    void enableVertexAttribArray(std::uint32_t index);
    void disableVertexAttribArray(std::uint32_t index);
    std::uint32_t getError() noexcept;

    struct AttributeState {
        std::uint32_t buffer{0};
        std::uint32_t size{4};
        std::uint32_t type{Float};
        bool normalized{false};
        std::uint32_t stride{0};
        std::size_t byteOffset{0};
        bool enabled{false};
        bool defined{false};
    };

    AttributeState attribute(std::uint32_t index) const noexcept;
    std::uint32_t maxAttributes() const noexcept { return maxAttributes_; }

private:
    static std::size_t typeSize(std::uint32_t type) noexcept;
    void setError(std::uint32_t error) noexcept;

    GraphicsCommandBridge& bridge_;
    GlObjectNameRegistry& names_;
    const std::uint32_t maxAttributes_;
    mutable std::mutex mutex_;
    std::unordered_map<std::uint32_t, AttributeState> attributes_;
    std::uint32_t error_{NoError};
};

} // namespace falkana::gd22081
