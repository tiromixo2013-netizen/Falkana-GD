#pragma once

#include <array>
#include <cstddef>

namespace falkana::core {

enum class Gd22RuntimeReadiness {
    Ready,
    MissingPhaseCallbacks
};

template <class Callback, std::size_t N>
constexpr Gd22RuntimeReadiness gd22CheckRuntimeReadiness(
    const std::array<Callback, N>& callbacks) noexcept {
    for (const auto& callback : callbacks) {
        if (!callback)
            return Gd22RuntimeReadiness::MissingPhaseCallbacks;
    }
    return Gd22RuntimeReadiness::Ready;
}

} // namespace falkana::core
