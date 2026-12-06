#pragma once

#include "Gd22081GraphicsCommandBridge.h"

#include <cstddef>
#include <cstdint>
#include <mutex>

namespace falkana::gd22081 {
class Gd22081GlBufferApi;

using GlVertexEnum = std::uint32_t;
using GlVertexUInt = std::uint32_t;
using GlVertexInt = std::int32_t;
using GlVertexSize = std::int32_t;

class Gd22081GlVertexInputApi final {
public:
    explicit Gd22081GlVertexInputApi(GraphicsCommandBridge& bridge,
                                     GlVertexUInt maxAttributes = 16)
        : bridge_(bridge), maxAttributes_(maxAttributes) {}

    bool vertexAttribPointer(GlVertexUInt index, GlVertexInt size,
                             GlVertexEnum type, bool normalized,
                             GlVertexSize stride, const void* pointer,
                             GlVertexUInt arrayBuffer);
    bool enableVertexAttribArray(GlVertexUInt index);
    bool disableVertexAttribArray(GlVertexUInt index);
    GlVertexEnum getError();

private:
    static constexpr GlVertexEnum GL_NO_ERROR_VALUE = 0;
    static constexpr GlVertexEnum GL_INVALID_ENUM_VALUE = 0x0500;
    static constexpr GlVertexEnum GL_INVALID_VALUE_VALUE = 0x0501;
    static constexpr GlVertexEnum GL_INVALID_OPERATION_VALUE = 0x0502;
    static constexpr GlVertexEnum GL_OUT_OF_MEMORY_VALUE = 0x0505;

    void setError(GlVertexEnum error) noexcept;
    bool validType(GlVertexEnum type) const noexcept;

    GraphicsCommandBridge& bridge_;
    const GlVertexUInt maxAttributes_;
    std::mutex mutex_;
    GlVertexEnum error_{GL_NO_ERROR_VALUE};
};

void installGd22081GlVertexInputApi(Gd22081GlVertexInputApi* api,
                                    Gd22081GlBufferApi* buffers) noexcept;
void uninstallGd22081GlVertexInputApi(Gd22081GlVertexInputApi* api) noexcept;
GlVertexEnum takeGd22081GlVertexInputError() noexcept;

} // namespace falkana::gd22081

#if defined(__GNUC__)
#define FALKANA_GLES_VERTEX_EXPORT __attribute__((visibility("default")))
#else
#define FALKANA_GLES_VERTEX_EXPORT
#endif
extern "C" {
FALKANA_GLES_VERTEX_EXPORT void glVertexAttribPointer(
    falkana::gd22081::GlVertexUInt index,
    falkana::gd22081::GlVertexInt size,
    falkana::gd22081::GlVertexEnum type,
    unsigned char normalized,
    falkana::gd22081::GlVertexSize stride,
    const void* pointer);
FALKANA_GLES_VERTEX_EXPORT void glEnableVertexAttribArray(
    falkana::gd22081::GlVertexUInt index);
FALKANA_GLES_VERTEX_EXPORT void glDisableVertexAttribArray(
    falkana::gd22081::GlVertexUInt index);
}
#undef FALKANA_GLES_VERTEX_EXPORT
