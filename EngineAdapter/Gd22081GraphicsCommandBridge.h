#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <list>
#include <mutex>
#include <memory>
#include <new>
#include <utility>
#include <vector>

namespace falkana::gd22081 {

// Falkana-owned semantic command vocabulary. These are not exported GL
// symbols; ABI thunks must validate/translate original arguments before
// submitting commands here.
enum class GraphicsCommandType : std::uint8_t {
    CreateBuffer, DeleteBuffer, UploadBuffer, BindArrayBuffer,
    BindElementBuffer,
    CreateTexture, DeleteTexture, UploadTexture, BindTexture,
    SetTextureParameter, GenerateMipmaps,
    CreateShader, DeleteShader, SetShaderSource, CompileShader,
    CreateProgram, DeleteProgram, AttachShader, BindAttributeLocation,
    LinkProgram, UseProgram, SetUniform,
    SetVertexAttribute, EnableVertexAttribute, DisableVertexAttribute,
    CreateFramebuffer, DeleteFramebuffer, BindFramebuffer,
    AttachFramebufferTexture, AttachFramebufferRenderbuffer,
    CreateRenderbuffer, DeleteRenderbuffer, AllocateRenderbuffer,
    SetRasterState, SetViewport, SetScissor, Clear,
    DrawArrays, DrawElements,
    QueryState, ReadPixels
};

struct VertexAttributeSnapshot {
    std::uint32_t buffer{}, size{}, type{}, stride{};
    std::size_t byteOffset{};
    bool normalized{}, enabled{}, defined{};
};

struct GraphicsCommand {
    GraphicsCommandType type{};
    // Common object/target/format/count fields keep frequent buffer/draw
    // commands compact and explicit.
    std::uint32_t object{}, target{}, format{}, count{}, first{}, indexType{};
    std::size_t byteOffset{};
    // Operation-specific scalar arguments (ABI thunks normalize GL enums to
    // engine values before submission). Current resource executor contracts:
    // CreateBuffer: args[0]=size, args[1]=GL usage enum; target=GL buffer target.
    // UploadBuffer: args[0]=1 for glBufferData, args[1]=store size;
    //               otherwise glBufferSubData uses byteOffset + payload.size().
    // CreateTexture: args[0..4]=width,height,depth,mips,arraySize;
    //                args[5..7]=Axmol PixelFormat, TextureUsage, TextureType.
    // UploadTexture: args[0..4]=width,height,level,layer,compressed(0/1).
    // payload stores copied data bytes; empty glBufferData payload means null.
    std::array<std::uint64_t, 8> args{};
    std::vector<std::byte> payload;
    // Keeps linked Axmol objects alive until their ordered render command executes.
    std::shared_ptr<void> retainedObject;
    std::array<VertexAttributeSnapshot, 32> vertexAttributes{};
    std::uint32_t vertexAttributeCount{0};
    std::array<std::uint32_t, 32> textureBindings{};
    std::uint32_t textureUnitCount{0};
};

class VulkanCommandSink {
public:
    virtual ~VulkanCommandSink() = default;
    virtual bool executeVulkan(const GraphicsCommand& command) = 0;
};

class GraphicsCommandBridge final {
public:
    bool submit(GraphicsCommand command) {
        std::lock_guard<std::mutex> lock(mutex_);
        try {
            queue_.emplace_back(std::move(command));
            return true;
        } catch (const std::bad_alloc&) {
            return false;
        }
    }

    // Atomically append a related command sequence. If queue growth fails,
    // remove every command appended by this call so callers never leave a
    // half-submitted resource operation behind.
    bool submitBatch(std::vector<GraphicsCommand>&& commands) {
        if (commands.empty())
            return true;
        std::lock_guard<std::mutex> lock(mutex_);
        std::size_t appended = 0;
        try {
            for (auto& command : commands) {
                queue_.emplace_back(std::move(command));
                ++appended;
            }
            return true;
        } catch (const std::bad_alloc&) {
            while (appended > 0) {
                --appended;
                queue_.pop_back();
            }
            return false;
        }
    }

    bool flush(VulkanCommandSink& sink) {
        std::list<GraphicsCommand> batch;
        {
            std::lock_guard<std::mutex> lock(mutex_);
            batch.splice(batch.end(), queue_);
        }
        while (!batch.empty()) {
            if (!sink.executeVulkan(batch.front())) {
                std::lock_guard<std::mutex> lock(mutex_);
                // Splicing the failed command and its tail is allocation-free:
                // an OOM during error recovery cannot lose queued GPU work.
                queue_.splice(queue_.begin(), batch, batch.begin(), batch.end());
                return false;
            }
            batch.pop_front();
        }
        return true;
    }

    std::size_t pending() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return queue_.size();
    }

private:
    mutable std::mutex mutex_;
    std::list<GraphicsCommand> queue_;
};

} // namespace falkana::gd22081
