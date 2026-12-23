#include "Gd22081SpawnTriggerActionAbi.h"

#include <array>
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstring>

using falkana::gd22081::abi::SpawnTriggerActionBytes;

int main() {
    std::array<std::byte, 52> raw{};
    const std::uint8_t unfinished = 0;
    const std::uint8_t notSkipped = 0;
    const double duration = 0.5;
    const double elapsed = 0.125;
    std::memcpy(raw.data(), &unfinished, 1);
    std::memcpy(raw.data() + 1, &notSkipped, 1);
    std::memcpy(raw.data() + 8, &duration, sizeof(duration));
    std::memcpy(raw.data() + 16, &elapsed, sizeof(elapsed));

    const bool stepped = SpawnTriggerActionBytes::step(raw, 0.25f);
    assert(stepped);
    falkana::gameplay::Gd22SpawnTriggerActionState snapshot{};
    const bool read = SpawnTriggerActionBytes::read(raw, snapshot);
    assert(read);
    assert(snapshot.finishedAt0 == 0);
    assert(std::abs(snapshot.elapsedAt16 - 0.375) < 1e-9);

    const bool completed = SpawnTriggerActionBytes::step(raw, 0.25f);
    assert(completed);
    const bool readCompleted = SpawnTriggerActionBytes::read(raw, snapshot);
    assert(readCompleted);
    assert(snapshot.finishedAt0 == 1);
    assert(std::abs(snapshot.elapsedAt16 - 0.625) < 1e-9);

    std::array<std::byte, 23> truncated{};
    const auto before = truncated;
    const bool truncatedStep = SpawnTriggerActionBytes::step(truncated, 1.0f);
    assert(!truncatedStep);
    assert(truncated == before);

    std::array<std::byte, 24> skipped{};
    const std::uint8_t skip = 1;
    const double longDuration = 2.0;
    const double initialElapsed = 0.25;
    std::memcpy(skipped.data() + 1, &skip, 1);
    std::memcpy(skipped.data() + 8, &longDuration, sizeof(longDuration));
    std::memcpy(skipped.data() + 16, &initialElapsed, sizeof(initialElapsed));
    const bool skippedStep = SpawnTriggerActionBytes::step(skipped, 1.0f);
    assert(skippedStep);
    const bool readSkipped = SpawnTriggerActionBytes::read(skipped, snapshot);
    assert(readSkipped);
    assert(snapshot.elapsedAt16 == initialElapsed);
    assert(snapshot.finishedAt0 == 0);
    return 0;
}
