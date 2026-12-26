#include "falkana/gameplay/game_layer_time_warp.hpp"

#include <cassert>
#include <cmath>

using namespace falkana::gameplay;

namespace {
struct ApplyCapture {
    int calls{};
    float value{};
};
void applyTimeWarp(void* context, float value) {
    auto& capture = *static_cast<ApplyCapture*>(context);
    ++capture.calls;
    capture.value = value;
}
void near(float actual, float expected) {
    assert(std::abs(actual - expected) < 1.0e-7f);
}
}

int main() {
    GameLayerTimeWarpState state{0.75f, 1.5f};
    ApplyCapture capture;

    GameLayerTimeWarpPort::update(state, 0.05f, applyTimeWarp, &capture);
    near(state.baseInterval, 0.1f);
    near(state.queuedTimeWarp, 0.0f);
    assert(capture.calls == 0);

    GameLayerTimeWarpPort::update(state, 0.1f, applyTimeWarp, &capture);
    near(state.baseInterval, 0.1f);
    assert(capture.calls == 0);

    GameLayerTimeWarpPort::update(state, 0.5f, applyTimeWarp, &capture);
    near(state.baseInterval, 0.5f);
    assert(capture.calls == 0);

    GameLayerTimeWarpPort::update(state, 1.0f, applyTimeWarp, &capture);
    near(state.baseInterval, 1.0f);
    assert(capture.calls == 1);
    near(capture.value, 1.0f);

    GameLayerTimeWarpPort::update(state, 2.0f, applyTimeWarp, &capture);
    near(state.baseInterval, 2.0f);
    assert(capture.calls == 1);

    GameLayerTimeWarpPort::update(state, 2.25f, applyTimeWarp, &capture);
    near(state.baseInterval, 2.0f);
    near(state.queuedTimeWarp, 0.0f);
    assert(capture.calls == 1);
}
