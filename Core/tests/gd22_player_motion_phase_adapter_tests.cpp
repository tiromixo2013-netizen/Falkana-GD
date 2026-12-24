#include "Gd22PlayerMotionPhaseAdapter.h"

#include <array>
#include <cassert>
#include <cstddef>
#include <cstring>

using namespace falkana;
using namespace falkana::gameplay;
using namespace falkana::gd22081::abi;

static void putDouble(std::array<std::byte, 0x0c30>& bytes,
                      PlayerObjectField field, double value) {
    std::memcpy(bytes.data() + offsetOf(field), &value, sizeof(value));
}

static void putByte(std::array<std::byte, 0x0c30>& bytes,
                    PlayerObjectField field, std::uint8_t value) {
    bytes[offsetOf(field)] = static_cast<std::byte>(value);
}

int main() {
    std::array<std::byte, 0x0c30> object{};
    putDouble(object, PlayerObjectField::Gravity, 1.0);
    putDouble(object, PlayerObjectField::ReferenceHeight, 0.0);
    putDouble(object, PlayerObjectField::YVelocity, 0.0);
    putDouble(object, PlayerObjectField::CurrentHeight, 12.0);
    putByte(object, PlayerObjectField::GravityFlipped, 0);
    putByte(object, PlayerObjectField::UpsideDown, 0);
    putByte(object, PlayerObjectField::FallingFlag99b, 0);
    putByte(object, PlayerObjectField::FallingFlagB40, 0);
    putByte(object, PlayerObjectField::FallingFlag99c, 0);
    putByte(object, PlayerObjectField::FallingFlag549, 0);
    putByte(object, PlayerObjectField::IsShip, 0);
    putByte(object, PlayerObjectField::IsBird, 0);
    putByte(object, PlayerObjectField::IsSwing, 0);
    putByte(object, PlayerObjectField::ModeFlag993, 0);
    putByte(object, PlayerObjectField::ModeFlag996, 0);

    Gd22PlayerMotionPhaseAdapter adapter;
    core::Gd22SimulationPipeline::PhaseCallbacks callbacks{};
    Gd22PlayerMotionFrameOutput consumed{};
    int outputs = 0;
    const bool adapterBound = adapter.bind(
        callbacks,
        [&](const core::Gd22PhaseContext&, Gd22PlayerMotionFrameInput& input) {
            input.playerBytes = {object.data(), object.size()};
            input.velocityCommand = PlayerVelocityCommandKind::Set;
            input.velocityValue = 12.345;
            input.jumpEligibility.onGround = true;
            input.jumpEligibility.jumpBuffered = true;
            return true;
        },
        [&](const core::Gd22PhaseContext&, const Gd22PlayerMotionFrameOutput& output) {
            consumed = output;
            ++outputs;
            return true;
        });
    assert(adapterBound);

    assert(callbacks[static_cast<std::size_t>(
        core::Gd22Phase::VelocitySamplingAndEffectTimers)]);
    assert(callbacks[static_cast<std::size_t>(
        core::Gd22Phase::PlayerInternalAndUpdate)]);

    const core::Gd22PhaseContext sample{
        core::Gd22Phase::VelocitySamplingAndEffectTimers, 4, 0, 1,
        1.0 / 240.0, 1.0 / 240.0, 1.0 / 240.0, 0};
    const core::Gd22PhaseContext update{
        core::Gd22Phase::PlayerInternalAndUpdate, 6, 0, 1,
        1.0 / 240.0, 1.0 / 240.0, 1.0 / 240.0, 0};
    callbacks[4](sample);
    callbacks[6](update);

    double storedVelocity = 0.0;
    std::memcpy(&storedVelocity,
        object.data() + offsetOf(PlayerObjectField::YVelocity),
        sizeof(storedVelocity));
    assert(storedVelocity == Gd22VerifiedPhysics::setYVelocity(12.345));
    assert(outputs == 1);
    assert(consumed.movingUp);
    assert(consumed.groundJumpRoute == GroundJumpRoute::StandardJump);
    assert(consumed.modes.activeMode() == 6);

    // Invalid/truncated input cannot mutate the original object.
    const auto before = object;
    Gd22PlayerMotionPhaseAdapter invalidAdapter;
    core::Gd22SimulationPipeline::PhaseCallbacks invalidCallbacks{};
    const bool invalidBound = invalidAdapter.bind(
        invalidCallbacks,
        [&](const core::Gd22PhaseContext&, Gd22PlayerMotionFrameInput& input) {
            input.playerBytes = {object.data(), offsetOf(PlayerObjectField::YVelocity)};
            input.velocityCommand = PlayerVelocityCommandKind::Set;
            input.velocityValue = -9.0;
            return true;
        },
        [](const core::Gd22PhaseContext&, const Gd22PlayerMotionFrameOutput&) {
            return true;
        });
    assert(invalidBound);
    invalidCallbacks[4](sample);
    invalidCallbacks[6](update);
    assert(object == before);

    // A late snapshot-field failure must not leave an earlier velocity write.
    Gd22PlayerMotionPhaseAdapter lateInvalidAdapter;
    core::Gd22SimulationPipeline::PhaseCallbacks lateInvalidCallbacks{};
    const bool lateInvalidBound = lateInvalidAdapter.bind(
        lateInvalidCallbacks,
        [&](const core::Gd22PhaseContext&, Gd22PlayerMotionFrameInput& input) {
            input.playerBytes = {object.data(),
                offsetOf(PlayerObjectField::FallingFlag549)};
            input.velocityCommand = PlayerVelocityCommandKind::Set;
            input.velocityValue = 88.0;
            return true;
        },
        [](const core::Gd22PhaseContext&, const Gd22PlayerMotionFrameOutput&) {
            return true;
        });
    assert(lateInvalidBound);
    lateInvalidCallbacks[4](sample);
    lateInvalidCallbacks[6](update);
    assert(object == before);

    // A rejected downstream phase consumer also leaves PlayerObject untouched.
    Gd22PlayerMotionPhaseAdapter rejectedAdapter;
    core::Gd22SimulationPipeline::PhaseCallbacks rejectedCallbacks{};
    const bool rejectedBound = rejectedAdapter.bind(
        rejectedCallbacks,
        [&](const core::Gd22PhaseContext&, Gd22PlayerMotionFrameInput& input) {
            input.playerBytes = {object.data(), object.size()};
            input.velocityCommand = PlayerVelocityCommandKind::Set;
            input.velocityValue = 77.0;
            return true;
        },
        [](const core::Gd22PhaseContext&, const Gd22PlayerMotionFrameOutput&) {
            return false;
        });
    assert(rejectedBound);
    rejectedCallbacks[4](sample);
    rejectedCallbacks[6](update);
    assert(object == before);
    return 0;
}
