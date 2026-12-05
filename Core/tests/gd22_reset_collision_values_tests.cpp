#include "Gd22ResetCollisionValues.h"

#include <cassert>

int main() {
    falkana::gameplay::Gd22CollisionScalarValues values{1.0, -2.0, 3.5, 9.0};
    falkana::gameplay::gd22ResetCollisionValues(values);
    assert(values.offset930 == 0.0);
    assert(values.offset938 == 0.0);
    assert(values.offset940 == 0.0);
    assert(values.offset948 == 0.0);
    return 0;
}
