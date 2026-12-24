#include "Gd22PlayerMotionPhaseAdapter.h"

#include <cmath>
#include <cstring>
#include <utility>

namespace falkana::gameplay {

bool Gd22PlayerMotionPhaseAdapter::bind(
    core::Gd22SimulationPipeline::PhaseCallbacks& callbacks,
    InputProvider inputProvider,
    OutputConsumer outputConsumer) {
    if (!inputProvider || !outputConsumer)
        return false;
    inputProvider_ = std::move(inputProvider);
    outputConsumer_ = std::move(outputConsumer);
    callbacks[static_cast<std::size_t>(
        core::Gd22Phase::VelocitySamplingAndEffectTimers)] =
        [this](const core::Gd22PhaseContext& context) { sample(context); };
    callbacks[static_cast<std::size_t>(
        core::Gd22Phase::PlayerInternalAndUpdate)] =
        [this](const core::Gd22PhaseContext& context) { update(context); };
    return true;
}

void Gd22PlayerMotionPhaseAdapter::sample(
    const core::Gd22PhaseContext& context) {
    pendingValid_ = false;
    lastSampleValid_ = false;
    output_ = {};
    Gd22PlayerMotionFrameInput candidate;
    if (!inputProvider_(context, candidate) ||
        !candidate.playerBytes.data ||
        !std::isfinite(candidate.velocityValue)) {
        return;
    }
    pending_ = candidate;
    pendingValid_ = true;
    lastSampleValid_ = true;
}

void Gd22PlayerMotionPhaseAdapter::update(
    const core::Gd22PhaseContext& context) {
    lastUpdateValid_ = false;
    if (!pendingValid_ || !outputConsumer_)
        return;

    using namespace gd22081::abi;
    const MutableOriginalObjectBytes& mutableBytes = pending_.playerBytes;
    if (!mutableBytes.contains(PlayerObjectField::YVelocity, sizeof(double)))
        return;

    const OriginalObjectBytes readOnly{mutableBytes.data, mutableBytes.size};
    Gd22PlayerMotionFrameOutput next;
    // Validate every snapshot field before touching the original PlayerObject.
    if (!PlayerObjectSnapshotReader::readPhysics(readOnly, next.physics) ||
        !PlayerObjectSnapshotReader::readFlying(readOnly, next.modes))
        return;

    double nextVelocity = next.physics.yVelocity;
    switch (pending_.velocityCommand) {
    case PlayerVelocityCommandKind::None:
        break;
    case PlayerVelocityCommandKind::Set:
        nextVelocity = Gd22VerifiedPhysics::setYVelocity(pending_.velocityValue);
        break;
    case PlayerVelocityCommandKind::Add:
        nextVelocity = Gd22VerifiedPhysics::addToYVelocity(
            next.physics.yVelocity, pending_.velocityValue);
        break;
    }

    if (!std::isfinite(nextVelocity))
        return;

    next.physics.yVelocity = nextVelocity;
    next.movingUp = next.physics.playerIsMovingUp();
    next.groundJumpRoute = Gd22GroundJumpEligibility::evaluate(
        pending_.jumpEligibility);
    if (!outputConsumer_(context, next))
        return;

    // Commit only after all ABI reads and the downstream consumer succeeded.
    if (pending_.velocityCommand != PlayerVelocityCommandKind::None) {
        std::memcpy(mutableBytes.data + offsetOf(PlayerObjectField::YVelocity),
                    &nextVelocity, sizeof(nextVelocity));
    }
    output_ = next;
    pendingValid_ = false;
    lastUpdateValid_ = true;
}

} // namespace falkana::gameplay
