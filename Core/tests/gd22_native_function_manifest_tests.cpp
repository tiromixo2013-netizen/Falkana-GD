#include "Gd22NativeFunctionManifest.h"

#include <cassert>

int main() {
    using namespace falkana::gameplay::abi22081;
    static_assert(kCriticalPlayerAndCollisionFunctions.size() == 10);
    static_assert(criticalRangesAreValid());

    const auto* jump = findCriticalRange(0x00634c40);
    const auto* move = findCriticalRange(0x0062b290);
    const auto* update = findCriticalRange(0x0063f4d8);
    const auto* objectCollision = findCriticalRange(0x0062ea78);
    const auto* layerCollision = findCriticalRange(0x00894970);

    assert(jump && jump->sizeBytes == 4284);
    assert(move && move->sizeBytes == 5512);
    assert(update && update->sizeBytes == 3324);
    assert(objectCollision && objectCollision->sizeBytes == 6768);
    assert(layerCollision && layerCollision->sizeBytes == 3956);
    assert(findCriticalRange(0x00634c44) == nullptr);
    return 0;
}
