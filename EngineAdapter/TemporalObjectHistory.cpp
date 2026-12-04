#include "TemporalObjectHistory.h"

namespace falkana::engine {

bool TemporalObjectHistory::beginFrame(std::uint64_t frameId) {
    if (_frameActive)
        return false;

    const bool consecutive = !_hasCommittedFrame ||
                             frameId == _lastCommittedFrame + 1;
    if (!consecutive) {
        _committed.clear();
        _historyValid = false;
    }

    _pending.clear();
    _activeFrame = frameId;
    _frameActive = true;
    return true;
}

TemporalObjectHistory::PreviousTransform TemporalObjectHistory::previousMvp(
    std::uint64_t stableObjectId, const ax::Mat4& currentMvp) const {
    PreviousTransform result{currentMvp, false};
    if (!_frameActive || !_historyValid || stableObjectId == 0)
        return result;

    const auto it = _committed.find(stableObjectId);
    if (it == _committed.end() || it->second.frameId != _lastCommittedFrame)
        return result;

    result.mvp = it->second.mvp;
    result.valid = true;
    return result;
}

bool TemporalObjectHistory::recordCurrent(std::uint64_t stableObjectId,
                                          const ax::Mat4& currentMvp) {
    if (!_frameActive || stableObjectId == 0)
        return false;

    _pending[stableObjectId] = Entry{currentMvp, _activeFrame};
    return true;
}

bool TemporalObjectHistory::endFrame() {
    if (!_frameActive)
        return false;

    _committed.swap(_pending);
    _pending.clear();
    _lastCommittedFrame = _activeFrame;
    _hasCommittedFrame = true;
    _historyValid = true;
    _frameActive = false;
    _activeFrame = 0;
    return true;
}

void TemporalObjectHistory::invalidate() noexcept {
    _committed.clear();
    _pending.clear();
    _activeFrame = 0;
    _lastCommittedFrame = 0;
    _hasCommittedFrame = false;
    _historyValid = false;
    _frameActive = false;
}

} // namespace falkana::engine
