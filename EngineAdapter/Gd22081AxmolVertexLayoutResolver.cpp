#include "Gd22081AxmolVertexLayoutResolver.h"

#include <limits>
#include <vector>

namespace falkana::engine {
namespace {

constexpr std::uint32_t GL_UNSIGNED_BYTE_VALUE = 0x1401;
constexpr std::uint32_t GL_UNSIGNED_SHORT_VALUE = 0x1403;
constexpr std::uint32_t GL_FLOAT_VALUE = 0x1406;

bool fail(std::string* error, const char* message) {
    if (error)
        *error = message;
    return false;
}

bool mapFormat(const Gd22081VertexAttributeState& attribute,
               ax::rhi::VertexElementType& out,
               std::uint32_t& componentBytes) {
    using ax::rhi::VertexElementType;
    switch (attribute.componentType) {
    case GL_FLOAT_VALUE:
        componentBytes = sizeof(float);
        switch (attribute.componentCount) {
        case 1: out = VertexElementType::FLOAT; return true;
        case 2: out = VertexElementType::FLOAT2; return true;
        case 3: out = VertexElementType::FLOAT3; return true;
        case 4: out = VertexElementType::FLOAT4; return true;
        default: return false;
        }
    case GL_UNSIGNED_BYTE_VALUE:
        componentBytes = sizeof(std::uint8_t);
        if (attribute.componentCount == 4) {
            out = VertexElementType::UBYTE4;
            return true;
        }
        return false;
    case GL_UNSIGNED_SHORT_VALUE:
        componentBytes = sizeof(std::uint16_t);
        if (attribute.componentCount == 2) {
            out = VertexElementType::USHORT2;
            return true;
        }
        if (attribute.componentCount == 4) {
            out = VertexElementType::USHORT4;
            return true;
        }
        return false;
    default:
        return false;
    }
}

} // namespace

bool Gd22081AxmolVertexLayoutResolver::resolve(
    const ax::rhi::Program& program,
    const Gd22081GlVertexInputState& state,
    ax::rhi::VertexLayoutDesc& outLayout,
    std::uint32_t& outVertexBuffer,
    std::string* outError) {
    outLayout.clear();
    outVertexBuffer = 0;
    if (outError)
        outError->clear();

    const auto& activeInputs = program.getActiveVertexInputs();
    if (activeInputs.empty())
        return fail(outError, "linked program has no reflected vertex inputs");

    struct PendingAttribute {
        const ax::rhi::VertexInputDesc* input;
        Gd22081VertexAttributeState state;
        ax::rhi::VertexElementType format;
        std::uint32_t effectiveStride;
    };

    std::vector<PendingAttribute> pending;
    pending.reserve(activeInputs.size());
    std::uint32_t sharedBuffer = 0;
    std::uint32_t sharedStride = 0;

    for (const auto& entry : activeInputs) {
        const auto& input = entry.second;
        if (input.location < 0 ||
            static_cast<std::uint32_t>(input.location) >= state.maxAttributes())
            return fail(outError, "active shader input location exceeds GLES attribute limits");

        Gd22081VertexAttributeState attribute{};
        if (!state.get(static_cast<std::uint32_t>(input.location), attribute) ||
            !attribute.configured || !attribute.enabled)
            return fail(outError, "active shader input has no enabled GLES vertex array");

        if (attribute.bufferName == 0)
            return fail(outError, "client-memory vertex arrays are not supported");

        ax::rhi::VertexElementType format{};
        std::uint32_t componentBytes = 0;
        if (!mapFormat(attribute, format, componentBytes))
            return fail(outError, "GLES vertex format is not representable by pinned Axmol RHI");

        const std::uint64_t elementBytes =
            static_cast<std::uint64_t>(componentBytes) * attribute.componentCount;
        const std::uint64_t effectiveStride =
            attribute.stride == 0 ? elementBytes : attribute.stride;
        if (effectiveStride == 0 ||
            effectiveStride > static_cast<std::uint64_t>(std::numeric_limits<int>::max()) ||
            attribute.byteOffset > std::numeric_limits<unsigned int>::max())
            return fail(outError, "vertex stride or offset exceeds Axmol layout limits");

        if (sharedBuffer == 0) {
            sharedBuffer = attribute.bufferName;
            sharedStride = static_cast<std::uint32_t>(effectiveStride);
        } else if (sharedBuffer != attribute.bufferName) {
            return fail(outError, "pinned Axmol VertexLayout supports one vertex buffer; GLES attributes use multiple VBOs");
        } else if (sharedStride != effectiveStride) {
            return fail(outError, "pinned Axmol VertexLayout requires one common per-vertex stride");
        }

        pending.push_back({&input, attribute, format, sharedStride});
    }

    outLayout.startLayout(pending.size());
    for (const auto& attribute : pending) {
        outLayout.addAttrib(attribute.input, attribute.format,
                            attribute.state.byteOffset,
                            attribute.state.normalized, 0);
    }
    outLayout.endLayout(static_cast<int>(sharedStride));

    if (!outLayout.isValid() || outLayout.getBindings().size() != pending.size()) {
        outLayout.clear();
        return fail(outError, "Axmol rejected the resolved vertex layout");
    }

    outVertexBuffer = sharedBuffer;
    return true;
}

} // namespace falkana::engine
