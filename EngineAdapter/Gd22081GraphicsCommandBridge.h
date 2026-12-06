#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <mutex>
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
    // SetVertexAttribute: object=GL_ARRAY_BUFFER name, first=attribute index,
    //   count=component count, format=GL component type; args[0]=normalized,
    //   args[1]=byte stride, args[2]=byte offset within the captured VBO.
    // payload stores copied data bytes; empty glBufferData payload means null.
    std::array<std::uint64_t, 8> args{};
    std::vector<std::byte> payload;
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

    bool flush(VulkanCommandSink& sink) {
        std::deque<GraphicsCommand> batch;
        {
            std::lock_guard<std::mutex> lock(mutex_);
            batch.swap(queue_);
        }
        for (std::size_t i = 0; i < batch.size(); ++i) {
            if (!sink.executeVulkan(batch[i])) {
                std::lock_guard<std::mutex> lock(mutex_);
                for (std::size_t pending = batch.size(); pending > i; --pending)
                    queue_.emplace_front(std::move(batch[pending - 1]));
                return false;
            }
        }
        return true;
    }

    std::size_t pending() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return queue_.size();
    }

private:
    mutable std::mutex mutex_;
    std::deque<GraphicsCommand> queue_;
};

} // namespace falkana::gd22081
