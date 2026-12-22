#pragma once

#include "Gd22081GlObjectNameRegistry.h"
#include "Gd22081GraphicsCommandBridge.h"

#include <cstddef>
#include <cstdint>
#include <mutex>
#include <unordered_map>

namespace falkana::gd22081 {

// GLES 2 buffer API semantic adapter. It translates API state/arguments into
// Falkana-owned commands; it does not execute GLES or touch game simulation.
class Gd22081GlesBufferTranslator final {
public:
    using Name = std::uint32_t;

    static constexpr std::uint32_t ArrayBuffer = 0x8892;
    static constexpr std::uint32_t ElementArrayBuffer = 0x8893;
    static constexpr std::uint32_t StaticDraw = 0x88E4;
    static constexpr std::uint32_t DynamicDraw = 0x88E8;
    static constexpr std::uint32_t StreamDraw = 0x88E0;

    static constexpr std::uint32_t NoError = 0;
    static constexpr std::uint32_t InvalidEnum = 0x0500;
    static constexpr std::uint32_t InvalidValue = 0x0501;
    static constexpr std::uint32_t InvalidOperation = 0x0502;
    static constexpr std::uint32_t OutOfMemory = 0x0505;

    static constexpr std::size_t MaxBufferBytes = 64u * 1024u * 1024u;

    Gd22081GlesBufferTranslator(GraphicsCommandBridge& bridge,
                                GlObjectNameRegistry& names)
        : bridge_(bridge), names_(names) {}

    void genBuffers(std::int32_t count, Name* output);
    void deleteBuffers(std::int32_t count, const Name* buffers);
    void bindBuffer(std::uint32_t target, Name buffer);
    void bufferData(std::uint32_t target, std::ptrdiff_t size,
                    const void* data, std::uint32_t usage);
    void bufferSubData(std::uint32_t target, std::ptrdiff_t offset,
                       std::ptrdiff_t size, const void* data);
    std::uint32_t getError() noexcept;

    Name boundArrayBuffer() const noexcept;
    Name boundElementBuffer() const noexcept;

private:
    struct BufferState {
        std::size_t size{0};
        std::uint32_t usage{StaticDraw};
        bool allocated{false};
    };

    static bool validTarget(std::uint32_t target) noexcept;
    static bool validUsage(std::uint32_t usage) noexcept;
    Name& bindingFor(std::uint32_t target) noexcept;
    const Name& bindingFor(std::uint32_t target) const noexcept;
    void setError(std::uint32_t error) noexcept;
    bool submitBufferAllocation(Name name, std::size_t size,
                                std::uint32_t target, std::uint32_t usage,
                                const void* data);

    GraphicsCommandBridge& bridge_;
    GlObjectNameRegistry& names_;
    mutable std::mutex mutex_;
    std::unordered_map<Name, BufferState> buffers_;
    Name arrayBuffer_{0};
    Name elementBuffer_{0};
    std::uint32_t error_{NoError};
};

} // namespace falkana::gd22081
