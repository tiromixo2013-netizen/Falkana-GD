#include "Gd22081TimeWarpStateAdapter.h"

#include <array>
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstring>
#include <cmath>

using namespace falkana::gd22081::abi;

static float readFloat(const std::array<std::byte, 0x340>& bytes, std::size_t offset) {
    float value = -999.0f;
    std::memcpy(&value, bytes.data() + offset, sizeof(value));
    return value;
}

int main() {
    std::array<std::byte, 0x340> storage{};
    GJBaseGameLayerMutableBytes view{storage.data(), storage.size()};
    Gd22081TimeWarpResult result{};

    assert(Gd22081TimeWarpStateAdapter::apply(view, 1.5f, result));
    assert(std::fabs(readFloat(storage, 0x330) - 1.5f) < 0.0001f);
    assert(readFloat(storage, 0x334) == 0.0f);
    assert(!result.clamped && !result.originalUnityVirtualCallRequired);

    assert(Gd22081TimeWarpStateAdapter::apply(view, 0.1f, result));
    assert(result.clamped && result.appliedTimewarp == 2.0f);
    assert(readFloat(storage, 0x330) == 2.0f);

    assert(Gd22081TimeWarpStateAdapter::apply(view, 2.5f, result));
    assert(result.clamped && result.appliedTimewarp == 2.0f);

    assert(Gd22081TimeWarpStateAdapter::apply(view, 1.0f, result));
    assert(!result.clamped && result.originalUnityVirtualCallRequired);

    auto truncated = view;
    truncated.size = 0x333;
    const auto before = storage;
    assert(!Gd22081TimeWarpStateAdapter::apply(truncated, 1.25f, result));
    assert(storage == before);

    assert(!Gd22081TimeWarpStateAdapter::apply(view, NAN, result));
    return 0;
}
