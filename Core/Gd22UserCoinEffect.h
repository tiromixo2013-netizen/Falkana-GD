#pragma once

#include <string_view>

namespace falkana::gameplay {

struct Gd22UserCoinEffectPlan {
    bool shouldQueryUniqueCoin{false};
    bool cacheUniqueCoinResult{false};
    bool cachedUniqueCoinValue{false};
    bool shouldCreateParticle{false};
    bool tintParticleWhenCreated{false};
    bool shouldSetParticleOffset{false};
    int particleObjectType{0};
    int particleTag{0};
    int particlePositionTypeRaw{2};
    float particleOffsetX{0.0f};
    float particleOffsetY{0.0f};
    std::string_view particlePlist{};
};

// Pure, engine-neutral decision plan reconstructed from GD 2.2081
// EnhancedGameObject::updateUserCoin (Android64). The caller supplies the
// result of GJBaseGameLayer::hasUniqueCoin; the adapter performs engine calls.
[[nodiscard]] inline Gd22UserCoinEffectPlan makeGd22UserCoinEffectPlan(
    bool editorEnabled,
    bool uniqueCoin,
    int objectType,
    int objectId) noexcept {
    Gd22UserCoinEffectPlan plan{};
    if (editorEnabled)
        return plan;

    plan.shouldQueryUniqueCoin = true;
    plan.cacheUniqueCoinResult = true;
    plan.cachedUniqueCoinValue = uniqueCoin;
    if (uniqueCoin)
        return plan;

    plan.shouldCreateParticle = true;
    plan.tintParticleWhenCreated = objectId != 0x8e;
    plan.shouldSetParticleOffset = true;
    plan.particleObjectType = objectType;
    plan.particleTag = 0;
    plan.particlePositionTypeRaw = 2;
    plan.particleOffsetX = 0.0f;
    plan.particleOffsetY = -19.0f;
    plan.particlePlist = "coinEffect.plist";
    return plan;
}

} // namespace falkana::gameplay
