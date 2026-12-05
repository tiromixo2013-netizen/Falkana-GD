#include "Gd22DirectPortBatch.h"

#include <cassert>

using namespace falkana::gameplay;

int main() {
    assert(Gd22OriginalPredicates::flipMod(false) == 1);
    assert(Gd22OriginalPredicates::flipMod(true) == -1);
    assert(!Gd22OriginalPredicates::isSafeFlip({0.0, 100.0, 1.0f}));
    assert(Gd22OriginalPredicates::isSafeFlip({10.0, 10.5, 1.0f}));
    assert(!Gd22OriginalPredicates::isSafeFlip({10.0, 11.0, 1.0f}));

    assert(Gd22OriginalPredicates::playerIsFalling({2.0, false, 1.0f}));
    assert(!Gd22OriginalPredicates::playerIsFalling({1.0, false, 1.0f}));
    assert(Gd22OriginalPredicates::playerIsFalling({-2.0, true, 1.0f}));
    assert(!Gd22OriginalPredicates::playerIsFalling({-1.0, true, 1.0f}));
    return 0;
}
