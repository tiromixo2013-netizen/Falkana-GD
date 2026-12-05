#include "Gd22StopRotation.h"

#include <cassert>
#include <cmath>

using namespace falkana::gameplay;

int main() {
    Gd22StopRotationState state;
    state.rotationActive708 = true;
    state.rotationActive709 = true;
    state.rotationActive658 = true;
    state.rotationSpeed700 = 7.25f;

    Gd22StopRotation::apply(state);

    assert(!state.rotationActive708);
    assert(!state.rotationActive709);
    assert(!state.rotationActive658);
    assert(state.rotationSpeed700 == 0.0f);

    // Repeated application is idempotent, as are the native zero stores.
    Gd22StopRotation::apply(state);
    assert(!state.rotationActive708 && !state.rotationActive709);
    assert(!state.rotationActive658 && state.rotationSpeed700 == 0.0f);

    // Negative and non-finite prior values are overwritten, not propagated.
    state.rotationSpeed700 = NAN;
    state.rotationActive658 = true;
    Gd22StopRotation::apply(state);
    assert(state.rotationSpeed700 == 0.0f);
    assert(!state.rotationActive658);
    return 0;
}
