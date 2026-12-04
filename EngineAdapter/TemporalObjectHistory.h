#pragma once

#include <cstdint>
#include <unordered_map>

#include "axmol/math/Mat4.h"

namespace falkana::engine {

// Frame-transactional per-object transform history used by the auxiliary
// motion-vector shader. The previous transform is committed only after the
// whole scene frame completes, so objects are never compared against a
// partially rendered frame.
class TemporalObjectHistory {
public:
    struct PreviousTransform {
        ax::Mat4 mvp;
        bool valid{false};
    };

    bool beginFrame(std::uint64_t frameId);
    PreviousTransform previousMvp(std::uint64_t stableObjectId,
                                   const ax::Mat4& currentMvp) const;
    bool recordCurrent(std::uint64_t stableObjectId, const ax::Mat4& currentMvp);
    bool endFrame();
    void invalidate() noexcept;

    bool frameActive() const noexcept { return _frameActive; }
    bool historyValid() const noexcept { return _historyValid; }
    std::uint64_t lastCommittedFrame() const noexcept { return _lastCommittedFrame; }

private:
    struct Entry {
        ax::Mat4 mvp;
        std::uint64_t frameId{0};
    };

    std::unordered_map<std::uint64_t, Entry> _committed;
    std::unordered_map<std::uint64_t, Entry> _pending;
    std::uint64_t _activeFrame{0};
    std::uint64_t _lastCommittedFrame{0};
    bool _hasCommittedFrame{false};
    bool _historyValid{false};
    bool _frameActive{false};
};

} // namespace falkana::engine
