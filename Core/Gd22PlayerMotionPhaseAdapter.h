#pragma once

#include "Gd22GroundJumpEligibility.h"
#include "Gd22SimulationPipeline.h"
#include "Gd22VerifiedPhysics.h"
#include "Gd22081PlayerObjectSnapshotReader.h"
#include "Gd22081PlayerObjectStateMutator.h"

#include <functional>

namespace falkana::gameplay {

enum class PlayerVelocityCommandKind : unsigned char { None, Set, Add };

struct Gd22PlayerMotionFrameInput final {
    gd22081::abi::MutableOriginalObjectBytes playerBytes{};
    PlayerVelocityCommandKind velocityCommand{PlayerVelocityCommandKind::None};
    double velocityValue{0.0};
    Gd22GroundJumpInput jumpEligibility{};
};

struct Gd22PlayerMotionFrameOutput final {
    gd22081::abi::PlayerObjectPhysicsSnapshot physics{};
    gd22081::abi::PlayerObjectFlyingSnapshot modes{};
    GroundJumpRoute groundJumpRoute{GroundJumpRoute::None};
    bool movingUp{false};
};

class Gd22PlayerMotionPhaseAdapter final {
public:
    using InputProvider = std::function<bool(
        const core::Gd22PhaseContext&, Gd22PlayerMotionFrameInput&)>;
    using OutputConsumer = std::function<bool(
        const core::Gd22PhaseContext&, const Gd22PlayerMotionFrameOutput&)>;

    bool bind(core::Gd22SimulationPipeline::PhaseCallbacks& callbacks,
              InputProvider inputProvider, OutputConsumer outputConsumer);

    bool lastSampleValid() const noexcept { return lastSampleValid_; }
    bool lastUpdateValid() const noexcept { return lastUpdateValid_; }

    const Gd22PlayerMotionFrameOutput& lastOutput() const noexcept {
        return output_;
    }

private:
    void sample(const core::Gd22PhaseContext& context);
    void update(const core::Gd22PhaseContext& context);

    InputProvider inputProvider_;
    OutputConsumer outputConsumer_;
    Gd22PlayerMotionFrameInput pending_{};
    Gd22PlayerMotionFrameOutput output_{};
    bool pendingValid_{false};
    bool lastSampleValid_{false};
    bool lastUpdateValid_{false};
};

} // namespace falkana::gameplay
