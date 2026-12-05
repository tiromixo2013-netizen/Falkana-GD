#include "Gd22FlipGravityManifest.h"

#include <cassert>
#include <cstdint>

int main() {
    using namespace falkana::audit;
    assert(gd22FlipGravityStart == 0x0062e7d8);
    assert(gd22FlipGravitySize == 520);
    assert(gd22FlipGravityCallsites.size() == 14);
    assert(gd22FlipGravityMemory.size() == 17);
    assert(gd22FlipGravityCallsites[0].pc == 0x0062e800);
    assert(gd22FlipGravityCallsites[6].pc == 0x0062e8d4);
    assert(gd22FlipGravityCallsites[13].pc == 0x0062e9d8);
    assert(gd22FlipGravityMemory[0].offset == 0x0997);
    assert(gd22FlipGravityMemory[0].write);
    assert(gd22FlipGravityMemory[12].offset == 0x0978);
    assert(gd22FlipGravityMemory[12].write);
    assert(gd22FlipGravityMemory[16].offset == 0x099c);
    return 0;
}
