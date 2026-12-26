#include "falkana/gameplay/game_object_rect.hpp"

#include <cassert>
#include <cmath>

using namespace falkana::gameplay;

namespace {
void near(float actual, float expected) {
    assert(std::abs(actual - expected) < 1.0e-5f);
}
}

int main() {
    GameObjectRectInputs input;
    input.baseWidth = 20.0f;
    input.baseHeight = 10.0f;
    input.scaleX = 2.0f;
    input.scaleY = 3.0f;
    input.widthMultiplier = 0.5f;
    input.heightMultiplier = 2.0f;
    input.position = {100.0f, 50.0f};
    input.boxOffset = {3.0f, -4.0f};

    auto rect = GameObjectRectPort::getObjectRect(input);
    // 20*2*0.5 = 20; 10*3*2 = 60; center=(103,46).
    near(rect.origin.x, 93.0f);
    near(rect.origin.y, 16.0f);
    near(rect.size.x, 20.0f);
    near(rect.size.y, 60.0f);

    input.scaleX = -2.0f;
    input.scaleY = -3.0f;
    input.absoluteScaleMode = false;
    rect = GameObjectRectPort::getObjectRect(input);
    near(rect.origin.x, 113.0f);
    near(rect.origin.y, 76.0f);
    near(rect.size.x, -20.0f);
    near(rect.size.y, -60.0f);
    const auto normalized = rect.normalizedBounds();
    near(normalized.min.x, 93.0f);
    near(normalized.max.x, 113.0f);
    near(normalized.min.y, 16.0f);
    near(normalized.max.y, 76.0f);

    input.absoluteScaleMode = true;
    rect = GameObjectRectPort::getObjectRect(input);
    near(rect.origin.x, 93.0f);
    near(rect.origin.y, 16.0f);
    near(rect.size.x, 20.0f);
    near(rect.size.y, 60.0f);

    input.swapDimensions = true;
    rect = GameObjectRectPort::getObjectRect(input);
    // Width and height are swapped after multipliers: 60 x 20.
    near(rect.origin.x, 73.0f);
    near(rect.origin.y, 36.0f);
    near(rect.size.x, 60.0f);
    near(rect.size.y, 20.0f);
}
