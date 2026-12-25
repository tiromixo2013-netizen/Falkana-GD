#include "falkana/gameplay/flying_gravity_flip.hpp"

#include <cassert>
#include <vector>

using namespace falkana::gameplay;

int main() {
    std::vector<int> order;
    bool flippedArgument = false;
    double setVelocity = 0.0;
    int setReason = 0;
    int eventId = 0;
    int eventValue = -1;

    FlyingGravityFlipState state{};
    state.flag99C = true;
    state.flag95E = true;
    state.flag95D = true;
    state.gravityFlipped = false;
    state.verticalVelocity = 10.123456;
    state.eventManagerPresent = true;

    FlyingGravityFlipCallbacks callbacks{};
    callbacks.flipGravity = [&order, &flippedArgument](bool flipped, bool updateMode) {
        order.push_back(1);
        flippedArgument = flipped && updateMode;
    };
    callbacks.setYVelocity = [&order, &setVelocity, &setReason](double velocity, int reason) {
        order.push_back(2);
        setVelocity = velocity;
        setReason = reason;
    };
    callbacks.gameEventTriggered = [&order, &eventId, &eventValue](int id, int value) {
        order.push_back(3);
        eventId = id;
        eventValue = value;
    };

    const auto result = FlyingGravityFlipTransition::apply(state, callbacks);
    const float expectedFloat = static_cast<float>(10.123456) * 0.800000011920929F;
    assert(result.applied);
    assert(result.eventDispatched);
    assert(!state.flag95E);
    assert(state.gravityFlipped);
    assert(flippedArgument);
    assert(setVelocity == static_cast<double>(expectedFloat));
    assert(state.verticalVelocity == setVelocity);
    assert(setReason == 10);
    assert(eventId == 20);
    assert(eventValue == 0);
    assert((order == std::vector<int>{1, 2, 3}));

    FlyingGravityFlipState blocked{};
    blocked.flag99C = true;
    blocked.flag95E = true;
    blocked.flag95D = false;
    const auto blockedResult = FlyingGravityFlipTransition::apply(blocked, callbacks);
    assert(!blockedResult.applied);
    assert(blocked.flag95E);
    assert(!blocked.gravityFlipped);

    FlyingGravityFlipState noManager{};
    noManager.flag99C = true;
    noManager.flag95E = true;
    noManager.flag95D = true;
    const auto noManagerResult = FlyingGravityFlipTransition::apply(noManager, callbacks);
    assert(noManagerResult.applied);
    assert(!noManagerResult.eventDispatched);
    return 0;
}
