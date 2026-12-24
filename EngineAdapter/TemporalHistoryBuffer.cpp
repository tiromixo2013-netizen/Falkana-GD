#include "TemporalHistoryBuffer.h"

namespace falkana::engine {

TemporalHistoryBuffer::~TemporalHistoryBuffer() {
    invalidate();
    releaseTargets();
}

void TemporalHistoryBuffer::releaseTargets() noexcept {
    for (unsigned int i = 0; i < 2; ++i) {
        if (_passes[i]) {
            _passes[i]->release();
            _passes[i] = nullptr;
        }
        if (_targets[i]) {
            _targets[i]->release();
            _targets[i] = nullptr;
        }
    }
    _width = 0;
    _height = 0;
    _readIndex = 0;
    _writeIndex = 0;
    _previousReadIndex = 0;
    _hasFrameId = false;
    _historyValid = false;
    _writeHasPrevious = false;
    _previousValid = false;
    _active = false;
    _lastFrameId = 0;
    _activeFrameId = 0;
}

bool TemporalHistoryBuffer::initialize(int width, int height) {
    if (_active || width <= 0 || height <= 0)
        return false;

    if (_targets[0] && _targets[1] && _passes[0] && _passes[1] &&
        _width == width && _height == height)
        return true;

    releaseTargets();

    for (unsigned int i = 0; i < 2; ++i) {
        _targets[i] = ax::RenderTexture::create(
            width, height, ax::rhi::PixelFormat::RGBA8, ax::rhi::PixelFormat::NONE);
        if (!_targets[i]) {
            releaseTargets();
            return false;
        }
        _targets[i]->retain();

        _passes[i] = ax::RenderTexturePass::obtain(_targets[i]);
        if (!_passes[i]) {
            releaseTargets();
            return false;
        }
    }

    _width = width;
    _height = height;
    return true;
}

bool TemporalHistoryBuffer::beginWrite(std::uint64_t frameId, const ax::Camera* camera) {
    if (_active || !_targets[0] || !_targets[1] || !_passes[0] || !_passes[1])
        return false;

    // A skipped/duplicated frame invalidates temporal reuse; callers must not
    // interpolate across a discontinuity such as pause, resize, or scene reset.
    if (_hasFrameId && frameId != _lastFrameId + 1) {
        _historyValid = false;
        _previousValid = false;
    }

    _writeHasPrevious = _historyValid;
    _previousReadIndex = _readIndex;
    _writeIndex = _historyValid ? (1u - _readIndex) : 0u;
    _activeFrameId = frameId;
    _passes[_writeIndex]->begin(camera);
    if (!_passes[_writeIndex]->isActive())
        return false;

    _passes[_writeIndex]->clearAll(
        {.color = ax::Color(0, 0, 0, 0), .depth = 1.0f, .stencil = 0});
    _active = true;
    return true;
}

bool TemporalHistoryBuffer::endWrite() {
    if (!_active)
        return false;

    _passes[_writeIndex]->end();
    _active = false;
    _readIndex = _writeIndex;
    _lastFrameId = _activeFrameId;
    _hasFrameId = true;
    _historyValid = true;
    _previousValid = _writeHasPrevious;
    _writeHasPrevious = false;
    return true;
}

void TemporalHistoryBuffer::invalidate() noexcept {
    if (_active && _passes[_writeIndex])
        _passes[_writeIndex]->end();
    _active = false;
    _historyValid = false;
    _writeHasPrevious = false;
    _previousValid = false;
    _hasFrameId = false;
    _lastFrameId = 0;
    _activeFrameId = 0;
}

ax::Texture2D* TemporalHistoryBuffer::lastCompletedTexture() const noexcept {
    return _historyValid ? _targets[_readIndex] : nullptr;
}

ax::Texture2D* TemporalHistoryBuffer::previousCompletedTexture() const noexcept {
    return _previousValid ? _targets[_previousReadIndex] : nullptr;
}

ax::Texture2D* TemporalHistoryBuffer::currentWriteTexture() const noexcept {
    return _active ? _targets[_writeIndex] : nullptr;
}

} // namespace falkana::engine
