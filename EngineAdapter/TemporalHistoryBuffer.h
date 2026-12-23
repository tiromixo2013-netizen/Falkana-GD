#pragma once

#include <cstdint>

#include "axmol/base/EventListener.h"
#include "axmol/renderer/RenderTexture.h"
#include "axmol/renderer/RenderTexturePass.h"

namespace falkana::engine {

// Two-slot GPU frame history. The previous completed frame remains sampled
// while the next frame is rendered into the other slot; no CPU readback/copy.
class TemporalHistoryBuffer {
public:
    TemporalHistoryBuffer() = default;
    ~TemporalHistoryBuffer();

    TemporalHistoryBuffer(const TemporalHistoryBuffer&) = delete;
    TemporalHistoryBuffer& operator=(const TemporalHistoryBuffer&) = delete;

    bool initialize(int width, int height);
    bool beginWrite(std::uint64_t frameId, const ax::Camera* camera = nullptr);
    bool endWrite();
    void invalidate() noexcept;

    // Current completed color frame and the immediately preceding completed
    // frame are separate textures. The previous texture is valid only after
    // two consecutive successful writes.
    ax::Texture2D* lastCompletedTexture() const noexcept;
    ax::Texture2D* previousCompletedTexture() const noexcept;
    ax::Texture2D* currentWriteTexture() const noexcept;
    bool previousFrameValid() const noexcept { return _previousValid; }
    bool historyValid() const noexcept { return _historyValid; }
    bool active() const noexcept { return _active; }
    int width() const noexcept { return _width; }
    int height() const noexcept { return _height; }

private:
    void releaseTargets() noexcept;

    ax::RenderTexture* _targets[2]{nullptr, nullptr};
    ax::RenderTexturePass* _passes[2]{nullptr, nullptr};
    std::uint64_t _lastFrameId{0};
    std::uint64_t _activeFrameId{0};
    int _width{0};
    int _height{0};
    unsigned int _readIndex{0};
    unsigned int _writeIndex{0};
    unsigned int _previousReadIndex{0};
    bool _hasFrameId{false};
    bool _historyValid{false};
    bool _writeHasPrevious{false};
    bool _previousValid{false};
    bool _active{false};
};

} // namespace falkana::engine
