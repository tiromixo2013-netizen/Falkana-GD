#pragma once

#include "Gd22081GraphicsCommandBridge.h"

#include <cstddef>
#include <cstdint>
#include <mutex>

namespace falkana::gd22081 {

using GlDrawEnum = std::uint32_t;
using GlDrawInt = std::int32_t;
using GlDrawSize = std::int32_t;
using GlDrawUInt = std::uint32_t;
using GlDrawSizePtr = std::intptr_t;

// GLES2 draw-call front end. It validates the GLES-facing arguments and
// converts them into Falkana semantic commands; the Vulkan executor remains
// responsible for binding a compatible pipeline/vertex state and issuing
// vkCmdDraw/vkCmdDrawIndexed.
class Gd22081GlDrawApi final {
public:
    explicit Gd22081GlDrawApi(GraphicsCommandBridge& bridge) : bridge_(bridge) {}

    bool drawArrays(GlDrawEnum mode, GlDrawInt first, GlDrawSize count) {
        if (!validMode(mode) || first < 0 || count < 0) {
            setError(GL_INVALID_VALUE_OR_ENUM);
            return false;
        }
        GraphicsCommand command{};
        command.type = GraphicsCommandType::DrawArrays;
        command.format = mode;
        command.first = static_cast<std::uint32_t>(first);
        command.count = static_cast<std::uint32_t>(count);
        if (!bridge_.submit(std::move(command))) {
            setError(GL_OUT_OF_MEMORY);
            return false;
        }
        return true;
    }

    // This overload represents GLES glDrawElements when an element-array
    // buffer is bound. Client-memory indices are deliberately not accepted
    // until their lifetime/copy semantics are implemented.
    bool drawElements(GlDrawEnum mode, GlDrawSize count, GlDrawEnum indexType,
                     GlDrawSizePtr byteOffset, GlDrawUInt elementBuffer) {
        if (!validMode(mode) || count < 0 || byteOffset < 0 ||
            elementBuffer == 0 ||
            (indexType != GL_UNSIGNED_BYTE_VALUE &&
             indexType != GL_UNSIGNED_SHORT_VALUE)) {
            setError(GL_INVALID_VALUE_OR_ENUM);
            return false;
        }
        const std::size_t alignment =
            indexType == GL_UNSIGNED_SHORT_VALUE ? 2u : 1u;
        if (static_cast<std::size_t>(byteOffset) % alignment != 0) {
            setError(GL_INVALID_OPERATION);
            return false;
        }
        GraphicsCommand command{};
        command.type = GraphicsCommandType::DrawElements;
        command.object = elementBuffer;
        command.format = mode;
        command.count = static_cast<std::uint32_t>(count);
        command.indexType = indexType;
        command.byteOffset = static_cast<std::size_t>(byteOffset);
        if (!bridge_.submit(std::move(command))) {
            setError(GL_OUT_OF_MEMORY);
            return false;
        }
        return true;
    }

    GlDrawEnum getError() {
        std::lock_guard<std::mutex> lock(mutex_);
        const auto result = error_;
        error_ = GL_NO_ERROR_VALUE;
        return result;
    }

private:
    static constexpr GlDrawEnum GL_NO_ERROR_VALUE = 0;
    static constexpr GlDrawEnum GL_INVALID_ENUM_VALUE = 0x0500;
    static constexpr GlDrawEnum GL_INVALID_VALUE = 0x0501;
    static constexpr GlDrawEnum GL_INVALID_OPERATION = 0x0502;
    static constexpr GlDrawEnum GL_OUT_OF_MEMORY = 0x0505;
    static constexpr GlDrawEnum GL_POINTS_VALUE = 0x0000;
    static constexpr GlDrawEnum GL_LINES_VALUE = 0x0001;
    static constexpr GlDrawEnum GL_LINE_LOOP_VALUE = 0x0002;
    static constexpr GlDrawEnum GL_LINE_STRIP_VALUE = 0x0003;
    static constexpr GlDrawEnum GL_TRIANGLES_VALUE = 0x0004;
    static constexpr GlDrawEnum GL_TRIANGLE_STRIP_VALUE = 0x0005;
    static constexpr GlDrawEnum GL_TRIANGLE_FAN_VALUE = 0x0006;
    static constexpr GlDrawEnum GL_UNSIGNED_BYTE_VALUE = 0x1401;
    static constexpr GlDrawEnum GL_UNSIGNED_SHORT_VALUE = 0x1403;

    // GLES reports INVALID_ENUM for an unknown primitive/index enum and
    // INVALID_VALUE for negative scalar arguments. Kept separate from the
    // command queue so errors are consumed with GLES glGetError semantics.
    static constexpr GlDrawEnum GL_INVALID_VALUE_OR_ENUM = GL_INVALID_VALUE;

    static bool validMode(GlDrawEnum mode) noexcept {
        return mode == GL_POINTS_VALUE || mode == GL_LINES_VALUE ||
               mode == GL_LINE_LOOP_VALUE || mode == GL_LINE_STRIP_VALUE ||
               mode == GL_TRIANGLES_VALUE || mode == GL_TRIANGLE_STRIP_VALUE ||
               mode == GL_TRIANGLE_FAN_VALUE;
    }

    void setError(GlDrawEnum error) noexcept {
        std::lock_guard<std::mutex> lock(mutex_);
        if (error_ == GL_NO_ERROR_VALUE)
            error_ = error;
    }

    GraphicsCommandBridge& bridge_;
    std::mutex mutex_;
    GlDrawEnum error_{GL_NO_ERROR_VALUE};
};

} // namespace falkana::gd22081
