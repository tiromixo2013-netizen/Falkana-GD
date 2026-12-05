#include "GdRenderObjectTransform.h"

#include <cassert>
#include <cmath>

int main() {
    using falkana::gameplay::GdLevelObject;
    using falkana::gameplay::GdRenderObjectTransform;

    GdLevelObject object;
    object.properties = {
        {1, "8"}, {2, "240"}, {3, "120"},
        {4, "1"}, {5, "0"}, {6, "90"},
        {24, "3"}, {25, "7"}, {32, "1.5"}
    };
    const auto transform = GdRenderObjectTransform::fromObject(
        object, 240.0, 120.0, 40.0, 0.5, 90.0);
    assert(transform.valid);
    assert(std::fabs(transform.x - 100.0f) < 0.001f);
    assert(std::fabs(transform.y - 150.0f) < 0.001f);
    assert(transform.flipX && !transform.flipY);
    assert(transform.hasRotation && std::fabs(transform.rotation - 90.0f) < 0.001f);
    assert(transform.hasScale && std::fabs(transform.scale - 0.75f) < 0.001f);
    assert(transform.z == 7);

    const auto noOffset = GdRenderObjectTransform::fromObject(
        object, 240.0, 120.0, 0.0, 0.5, 90.0);
    assert(std::fabs(noOffset.x - 120.0f) < 0.001f);

    const auto invalidCamera = GdRenderObjectTransform::fromObject(
        object, 240.0, 120.0, 0.0, 0.0, 90.0);
    assert(!invalidCamera.valid);

    GdLevelObject missingId;
    const auto invalid = GdRenderObjectTransform::fromObject(
        missingId, 0.0, 0.0, 0.0, 1.0, 0.0);
    assert(!invalid.valid);
    return 0;
}
