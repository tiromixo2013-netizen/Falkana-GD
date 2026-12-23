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

    assert(Gd22OriginalPredicates::playerIsMovingUp(1.0, false));
    assert(!Gd22OriginalPredicates::playerIsMovingUp(-1.0, false));
    assert(Gd22OriginalPredicates::playerIsMovingUp(-1.0, true));
    assert(!Gd22OriginalPredicates::playerIsMovingUp(1.0, true));
    assert(!Gd22OriginalPredicates::playerIsMovingUp(0.0, false));
    assert(!Gd22OriginalPredicates::playerIsMovingUp(0.0, true));

    assert(Gd22OriginalPredicates::activeMode({true, false, false, false, false, false}) == 5);
    assert(Gd22OriginalPredicates::activeMode({false, false, false, false, true, false}) == 16);
    assert(Gd22OriginalPredicates::activeMode({false, false, false, false, false, false}) == 6);
    assert(Gd22OriginalPredicates::activeMode({false, false, false, false, false, true}) == 33);
    assert(!Gd22OriginalPredicates::isInBasicMode({true, false, false, false, true, false}));
    assert(Gd22OriginalPredicates::isInBasicMode({false, false, false, false, true, true}));
    assert(!Gd22OriginalPredicates::isInBasicMode({false, false, false, false, false, true}));

    // Any of the four original mode/state flags routes through the helper.
    assert(Gd22OriginalPredicates::playerIsFallingBugged(
        {0.4, 0.5, true, false, true, false, false, false}));
    assert(Gd22OriginalPredicates::playerIsFallingBugged(
        {0.4, -0.5, false, true, false, false, true, false}));
    return 0;
}
