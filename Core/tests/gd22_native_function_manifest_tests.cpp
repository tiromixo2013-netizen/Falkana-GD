#include "Gd22NativeFunctionManifest.h"

#include <cassert>

int main() {
    using namespace falkana::gameplay::abi22081;
    static_assert(kCriticalPlayerAndCollisionFunctions.size() == 18);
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
    const auto* timeMod = findCriticalRange(0x0085b220);
    const auto* moveStep = findCriticalRange(0x0089d1b4);
    assert(timeMod && timeMod->sizeBytes == 120);
    assert(moveStep && moveStep->sizeBytes == 304);
    const auto* specialUpdate = findCriticalRange(0x00622b40);
    assert(specialUpdate && specialUpdate->sizeBytes == 132);
    const auto* internalActions = findCriticalRange(0x00631f4c);
    const auto* gameEvent = findCriticalRange(0x00623f78);
    assert(internalActions && internalActions->sizeBytes == 12);
    assert(gameEvent && gameEvent->sizeBytes == 24);
    assert(findCriticalRange(0x00622ecc)->sizeBytes == 24);
    const auto* activateStreak = findCriticalRange(0x006295b0);
    assert(activateStreak && activateStreak->sizeBytes == 224);
    assert(findCriticalRange(0x006299a0)->sizeBytes == 108);
    assert(findCriticalRange(0x00634c44) == nullptr);
    return 0;
}
