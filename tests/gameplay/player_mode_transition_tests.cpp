#include "falkana/gameplay/player_mode_transition.hpp"

#include <cassert>
#include <vector>

using namespace falkana::gameplay;

namespace {
using M = PlayerModeToggle;
void expect(const PlayerModeTransitionPlan& plan,
            const std::vector<M>& expected) {
    assert(plan.count == expected.size());
    for (std::size_t i = 0; i < expected.size(); ++i) {
        assert(plan.calls[i].mode == expected[i]);
        assert(!plan.calls[i].enabled);
        assert(!plan.calls[i].noEffects);
    }
}
}

int main() {
    expect(PlayerModeTransition::planForTargetType(0x05U),
        {M::Bird,M::Roll,M::Dart,M::Robot,M::Spider,M::Swing});
    expect(PlayerModeTransition::planForTargetType(0x13U),
        {M::Fly,M::Roll,M::Dart,M::Robot,M::Spider,M::Swing});
    expect(PlayerModeTransition::planForTargetType(0x10U),
        {M::Fly,M::Bird,M::Dart,M::Robot,M::Spider,M::Swing});
    expect(PlayerModeTransition::planForTargetType(0x1AU),
        {M::Fly,M::Bird,M::Roll,M::Robot,M::Spider,M::Swing});
    expect(PlayerModeTransition::planForTargetType(0x1BU),
        {M::Fly,M::Bird,M::Roll,M::Dart,M::Spider,M::Swing});
    expect(PlayerModeTransition::planForTargetType(0x21U),
        {M::Fly,M::Bird,M::Roll,M::Dart,M::Robot,M::Swing});
    expect(PlayerModeTransition::planForTargetType(0x29U),
        {M::Fly,M::Bird,M::Roll,M::Dart,M::Robot,M::Spider});
    expect(PlayerModeTransition::planForTargetType(0xFFFFFFFFU),
        {M::Fly,M::Bird,M::Roll,M::Dart,M::Robot,M::Spider,M::Swing});

    std::vector<M> dispatched;
    PlayerModeTransition::dispatchShutdown(
        PlayerModeTransition::planForTargetType(0x21U),
        [&](M mode, bool enabled, bool noEffects) {
            assert(!enabled && !noEffects);
            dispatched.push_back(mode);
        });
    assert((dispatched == std::vector<M>{
        M::Fly,M::Bird,M::Roll,M::Dart,M::Robot,M::Swing}));

    dispatched.clear();
    PlayerModeTransition::dispatchShutdown(
        PlayerModeTransition::planForTargetType(0x05U),
        [&](M mode, bool, bool) { dispatched.push_back(mode); });
    assert(dispatched.size() == 6U);
    return 0;
}
