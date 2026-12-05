#include "Gd22DirectPortBatch.h"

#include <cassert>

using namespace falkana::gameplay;

int main() {
    assert(Gd22OriginalPredicates::flipMod(false) == 1);
    assert(Gd22OriginalPredicates::flipMod(true) == -1);
    assert(!Gd22OriginalPredicates::isSafeFlip({0.0, 100.0, 1.0f}));
    assert(Gd22OriginalPredicates::isSafeFlip({10.0, 10.5, 1.0f}));
    assert(!Gd22OriginalPredicates::isSafeFlip({10.0, 11.0, 1.0f}));

    assert(Gd22OriginalPredicates::playerIsFalling({0.5, false, 1.0f}));
    assert(!Gd22OriginalPredicates::playerIsFalling({2.0, false, 1.0f}));
    assert(Gd22OriginalPredicates::playerIsFalling({-0.5, true, 1.0f}));
    assert(!Gd22OriginalPredicates::playerIsFalling({-2.0, true, 1.0f}));

    assert(Gd22OriginalPredicates::playerIsFallingBugged(
        {0.4, 0.5, false, false, false, false, false, false}));
    assert(!Gd22OriginalPredicates::playerIsFallingBugged(
        {0.4, 1.0, false, false, false, false, false, false}));
    assert(Gd22OriginalPredicates::playerIsFallingBugged(
        {0.4, 1.0, false, true, false, false, false, false}));
    assert(!Gd22OriginalPredicates::playerIsFallingBugged(
        {0.4, 0.5, false, true, false, false, false, false}));

    // Any of the four original mode/state flags routes through the helper.
    assert(Gd22OriginalPredicates::playerIsFallingBugged(
        {0.4, 0.5, true, false, true, false, false, false}));
    assert(Gd22OriginalPredicates::playerIsFallingBugged(
        {0.4, -0.5, false, true, false, false, true, false}));

    // Exact isFlying() OR chain: all four source flags are independently sufficient.
    assert(!Gd22OriginalPredicates::isFlying({false, false, false, false}));
    assert(Gd22OriginalPredicates::isFlying({true, false, false, false}));
    assert(Gd22OriginalPredicates::isFlying({false, true, false, false}));
    assert(Gd22OriginalPredicates::isFlying({false, false, true, false}));
    assert(Gd22OriginalPredicates::isFlying({false, false, false, true}));
    assert(Gd22OriginalPredicates::isFlying({true, true, true, true}));
    return 0;
}
