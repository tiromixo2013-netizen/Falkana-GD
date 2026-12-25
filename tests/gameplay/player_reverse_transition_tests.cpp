#include "falkana/gameplay/player_reverse_transition.hpp"

#include <cassert>
#include <string>
#include <vector>

using namespace falkana::gameplay;

int main() {
    std::vector<std::string> calls;
    float scaleX = 0.0F;
    bool mirrored = false;
    PlayerReverseCallbacks callbacks{};
    callbacks.setSpriteMirror = [&](bool value) { calls.emplace_back("mirror"); mirrored = value; };
    callbacks.setSpriteScaleX = [&](float value) { calls.emplace_back("scale"); scaleX = value; };
    callbacks.updatePlayerGlow = [&]() { calls.emplace_back("glow"); };
    callbacks.updatePlayerArt = [&]() { calls.emplace_back("art"); };
    callbacks.createFadeOutDartStreak = [&]() { calls.emplace_back("fade"); };
    callbacks.resetHardStreak = [&]() { calls.emplace_back("reset-streak"); };
    callbacks.placeStreakPoint = [&]() { calls.emplace_back("place-streak"); };
    callbacks.runRotateAction = [&](bool enabled, int count) {
        assert(enabled && count == 1);
        calls.emplace_back("rotate");
    };

    PlayerReverseState changed{};
    changed.gravityOrReverse99B = true;
    changed.streakEnabled994 = true;
    changed.hasHardStreak950 = true;
    changed.ballMode993 = true;
    const auto changedResult = PlayerReverseTransition::apply(changed, true, callbacks);
    assert(changedResult.reverseFlagChanged);
    assert(changedResult.fadeOutStreakCreated);
    assert(changedResult.hardStreakReset);
    assert(changedResult.rotationRequested);
    assert(changed.rotationState9A0 == 2U);
    assert(changed.reverse99A && changed.spriteMirror1B9 && mirrored);
    assert(scaleX == 1.0F); // direction -1 times reverseMod -1
    assert((calls == std::vector<std::string>{
        "fade", "mirror", "scale", "glow", "art", "reset-streak",
        "place-streak", "rotate"}));

    calls.clear();
    PlayerReverseState unchanged{};
    unchanged.reverse99A = false;
    unchanged.gravityOrReverse99B = true;
    const auto unchangedResult = PlayerReverseTransition::apply(unchanged, false, callbacks);
    assert(!unchangedResult.reverseFlagChanged);
    assert(unchanged.rotationState9A0 == 0U);
    assert(!unchangedResult.fadeOutStreakCreated);
    assert((calls == std::vector<std::string>{"mirror", "scale", "glow", "art"}));
    assert(scaleX == -1.0F);

    calls.clear();
    PlayerReverseState noStreak{};
    noStreak.streakEnabled994 = false;
    noStreak.hasHardStreak950 = true;
    const auto noStreakResult = PlayerReverseTransition::apply(noStreak, true, callbacks);
    assert(noStreakResult.reverseFlagChanged);
    assert(!noStreakResult.fadeOutStreakCreated);
    assert(!noStreakResult.hardStreakReset);
    assert((calls == std::vector<std::string>{"mirror", "scale", "glow", "art"}));
    return 0;
}
