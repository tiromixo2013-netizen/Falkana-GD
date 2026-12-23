#include "Gd22081TimeWarpStateAdapter.h"

#include <cmath>
#include <cstring>

namespace falkana::gd22081::abi {

bool Gd22081TimeWarpStateAdapter::apply(
    const GJBaseGameLayerMutableBytes& layer,
    float requestedTimewarp,
    Gd22081TimeWarpResult& output) noexcept {
    if (!std::isfinite(requestedTimewarp) ||
        !layer.contains(GJBaseGameLayerMutableBytes::timewarpOffset, sizeof(float)) ||
        !layer.contains(GJBaseGameLayerMutableBytes::secondaryTimewarpOffset, sizeof(float))) {
        return false;
    }

    // ARM64 disassembly clamps values > 2.0 and <= 0.1 to 2.0, and
    // clears the adjacent float state at +0x334 on every path.
    const bool clamped = requestedTimewarp > maximumAcceptedTimewarp ||
                         requestedTimewarp <= minimumAcceptedTimewarp;
    const float applied = clamped ? maximumAcceptedTimewarp : requestedTimewarp;
    const float cleared = 0.0f;

    std::memcpy(layer.data + GJBaseGameLayerMutableBytes::timewarpOffset,
                &applied, sizeof(applied));
    std::memcpy(layer.data + GJBaseGameLayerMutableBytes::secondaryTimewarpOffset,
                &cleared, sizeof(cleared));

    output.appliedTimewarp = applied;
    output.clamped = clamped;
    output.originalUnityVirtualCallRequired = (applied == 1.0f);
    return true;
}

} // namespace falkana::gd22081::abi
