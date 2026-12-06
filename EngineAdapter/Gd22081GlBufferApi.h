#pragma once

#include "Gd22081GlObjectNameRegistry.h"
#include "Gd22081GraphicsCommandBridge.h"

#include <cstddef>
#include <cstdint>
#include <mutex>
#include <unordered_map>
#include <vector>

namespace falkana::gd22081 {

using GlEnum = std::uint32_t;
using GlUInt = std::uint32_t;
using GlInt = std::int32_t;
using GlSize = std::intptr_t;

inline constexpr GlEnum GL_NO_ERROR_VALUE = 0;
inline constexpr GlEnum GL_INVALID_ENUM_VALUE = 0x0500;
inline constexpr GlEnum GL_INVALID_VALUE_VALUE = 0x0501;
inline constexpr GlEnum GL_INVALID_OPERATION_VALUE = 0x0502;
inline constexpr GlEnum GL_OUT_OF_MEMORY_VALUE = 0x0505;
inline constexpr GlEnum GL_ARRAY_BUFFER_VALUE = 0x8892;
inline constexpr GlEnum GL_ELEMENT_ARRAY_BUFFER_VALUE = 0x8893;
inline constexpr GlEnum GL_STATIC_DRAW_VALUE = 0x88E4;
inline constexpr GlEnum GL_DYNAMIC_DRAW_VALUE = 0x88E8;
inline constexpr GlEnum GL_STREAM_DRAW_VALUE = 0x88E0;

class Gd22081GlBufferApi final {
public:
    explicit Gd22081GlBufferApi(GraphicsCommandBridge& bridge) : bridge_(bridge) {}

    void genBuffers(GlInt count, GlUInt* names);
    void deleteBuffers(GlInt count, const GlUInt* names);
    void bindBuffer(GlEnum target, GlUInt name);
    void bufferData(GlEnum target, GlSize size, const void* data, GlEnum usage);
    void bufferSubData(GlEnum target, GlSize offset, GlSize size, const void* data);
    GlEnum getError();

    std::size_t bufferObjectCount() const;
    GlUInt boundBuffer(GlEnum target) const;

private:
    struct BufferRecord {
        GlEnum usage{GL_STATIC_DRAW_VALUE};
        std::vector<std::byte> shadow;
        bool arrayTargetUsed{false};
        bool elementTargetUsed{false};
        bool hasStorage{false};
    };

    static bool validTarget(GlEnum target) noexcept;
    static bool validUsage(GlEnum usage) noexcept;
    GlUInt& bindingFor(GlEnum target);
    const GlUInt& bindingFor(GlEnum target) const;
    void setError(GlEnum error) noexcept;
    bool submitStorage(GlUInt name, BufferRecord& record, bool firstAllocation);

    GraphicsCommandBridge& bridge_;
    mutable std::mutex mutex_;
    GlObjectNameRegistry names_;
    std::unordered_map<GlUInt, BufferRecord> buffers_;
    GlUInt arrayBinding_{0};
    GlUInt elementBinding_{0};
    GlEnum error_{GL_NO_ERROR_VALUE};
};

void installGd22081GlBufferApi(Gd22081GlBufferApi* api) noexcept;
void uninstallGd22081GlBufferApi(Gd22081GlBufferApi* api) noexcept;

} // namespace falkana::gd22081

#if defined(__GNUC__)
#define FALKANA_GLES_EXPORT __attribute__((visibility("default")))
#else
#define FALKANA_GLES_EXPORT
#endif

extern "C" {
FALKANA_GLES_EXPORT void glGenBuffers(falkana::gd22081::GlInt count,
                                      falkana::gd22081::GlUInt* buffers);
FALKANA_GLES_EXPORT void glDeleteBuffers(falkana::gd22081::GlInt count,
                                         const falkana::gd22081::GlUInt* buffers);
FALKANA_GLES_EXPORT void glBindBuffer(falkana::gd22081::GlEnum target,
                                      falkana::gd22081::GlUInt buffer);
FALKANA_GLES_EXPORT void glBufferData(falkana::gd22081::GlEnum target,
                                      falkana::gd22081::GlSize size,
                                      const void* data,
                                      falkana::gd22081::GlEnum usage);
FALKANA_GLES_EXPORT void glBufferSubData(falkana::gd22081::GlEnum target,
                                         falkana::gd22081::GlSize offset,
                                         falkana::gd22081::GlSize size,
                                         const void* data);
FALKANA_GLES_EXPORT falkana::gd22081::GlEnum glGetError();
}

#undef FALKANA_GLES_EXPORT
