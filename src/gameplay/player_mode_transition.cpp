#include "falkana/gameplay/player_mode_transition.hpp"

namespace falkana::gameplay {
namespace {

void append(PlayerModeTransitionPlan& plan, PlayerModeToggle mode) noexcept {
    if (plan.count < plan.calls.size()) {
        plan.calls[plan.count++] = PlayerModeDisableCall{mode, false, false};
    }
}

} // namespace

PlayerModeTransitionPlan PlayerModeTransition::planForTargetType(
    std::uint32_t type) noexcept {
    PlayerModeTransitionPlan plan{};

    if (type == 0x05U) {
        append(plan, PlayerModeToggle::Bird);
        append(plan, PlayerModeToggle::Roll);
        append(plan, PlayerModeToggle::Dart);
        append(plan, PlayerModeToggle::Robot);
        append(plan, PlayerModeToggle::Spider);
        append(plan, PlayerModeToggle::Swing);
        return plan;
    }

    append(plan, PlayerModeToggle::Fly);

    if (type == 0x13U) {
        append(plan, PlayerModeToggle::Roll);
        append(plan, PlayerModeToggle::Dart);
        append(plan, PlayerModeToggle::Robot);
        append(plan, PlayerModeToggle::Spider);
        append(plan, PlayerModeToggle::Swing);
        return plan;
    }

    append(plan, PlayerModeToggle::Bird);

    if (type == 0x10U) {
        append(plan, PlayerModeToggle::Dart);
        append(plan, PlayerModeToggle::Robot);
        append(plan, PlayerModeToggle::Spider);
        append(plan, PlayerModeToggle::Swing);
        return plan;
    }

    append(plan, PlayerModeToggle::Roll);

    if (type == 0x1AU) {
        append(plan, PlayerModeToggle::Robot);
        append(plan, PlayerModeToggle::Spider);
        append(plan, PlayerModeToggle::Swing);
        return plan;
    }

    append(plan, PlayerModeToggle::Dart);

    if (type == 0x1BU) {
        append(plan, PlayerModeToggle::Spider);
        append(plan, PlayerModeToggle::Swing);
        return plan;
    }

    append(plan, PlayerModeToggle::Robot);

    if (type == 0x21U) {
        // The original branch jumps to the final Swing toggle and deliberately
        // skips toggleSpiderMode(false, false): Spider is the destination mode.
        append(plan, PlayerModeToggle::Swing);
        return plan;
    }

    append(plan, PlayerModeToggle::Spider);

    if (type != 0x29U) {
        append(plan, PlayerModeToggle::Swing);
    }
    return plan;
}

void PlayerModeTransition::dispatchShutdown(
    const PlayerModeTransitionPlan& plan,
    const Dispatch& dispatch) {
    if (!dispatch) return;
    const std::size_t count = plan.count < plan.calls.size()
        ? plan.count : plan.calls.size();
    for (std::size_t i = 0; i < count; ++i) {
        const auto& call = plan.calls[i];
        dispatch(call.mode, call.enabled, call.noEffects);
    }
}

} // namespace falkana::gameplay
