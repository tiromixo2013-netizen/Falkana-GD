#include "falkana/gameplay/game_object_factory_transform.hpp"

#include <cassert>
#include <cmath>
#include <limits>

using namespace falkana::gameplay;

int main() {
    const auto absent = decodeGameObjectRecordCommonFields(parseObjectRecord("").fields);
    const auto defaults = resolveGameObjectFactoryTransform(absent);
    assert(defaults.x == 0.0F);
    assert(defaults.y == 90.0F);
    assert(!defaults.flipX && !defaults.flipY);
    assert(defaults.rotation == 0.0F);

    const auto explicitValues = decodeGameObjectRecordCommonFields(
        parseObjectRecord("2,12.5,3,-40,4,1,5,0,6,45").fields);
    const auto resolved = resolveGameObjectFactoryTransform(explicitValues);
    assert(resolved.x == 12.5F);
    assert(resolved.y == -40.0F);
    assert(resolved.flipX);
    assert(!resolved.flipY);
    assert(resolved.rotation == 45.0F);

    const auto nanValues = decodeGameObjectRecordCommonFields(
        parseObjectRecord("2,nan,3,nan,6,nan").fields);
    const auto sanitized = resolveGameObjectFactoryTransform(nanValues);
    assert(sanitized.x == 0.0F);
    assert(sanitized.y == 0.0F);
    assert(sanitized.rotation == 0.0F);

    const auto zeroY = decodeGameObjectRecordCommonFields(
        parseObjectRecord("2,5,3,0").fields);
    assert(resolveGameObjectFactoryTransform(zeroY).y == 0.0F);
    return 0;
}
