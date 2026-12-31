#include "Gd22UserCoinEffect.h"

int main() {
    using falkana::gameplay::makeGd22UserCoinEffectPlan;

    const auto editor = makeGd22UserCoinEffectPlan(true, false, 7, 100);
    if (editor.shouldQueryUniqueCoin || editor.cacheUniqueCoinResult ||
        editor.shouldCreateParticle || editor.shouldSetParticleOffset)
        return 1;

    const auto unique = makeGd22UserCoinEffectPlan(false, true, 7, 100);
    if (!unique.shouldQueryUniqueCoin || !unique.cacheUniqueCoinResult ||
        !unique.cachedUniqueCoinValue || unique.shouldCreateParticle ||
        unique.shouldSetParticleOffset)
        return 2;

    const auto normal = makeGd22UserCoinEffectPlan(false, false, 0x123, 100);
    if (!normal.shouldQueryUniqueCoin || !normal.cacheUniqueCoinResult ||
        normal.cachedUniqueCoinValue || !normal.shouldCreateParticle ||
        !normal.tintParticleWhenCreated || !normal.shouldSetParticleOffset)
        return 3;
    if (normal.particleObjectType != 0x123 || normal.particleTag != 0 ||
        normal.particlePositionTypeRaw != 2 ||
        normal.particleOffsetX != 0.0f || normal.particleOffsetY != -19.0f ||
        normal.particlePlist != "coinEffect.plist")
        return 4;

    // Special object ID suppresses color adjustment, but not particle creation
    // or the particle-offset write.
    const auto special = makeGd22UserCoinEffectPlan(false, false, 5, 0x8e);
    if (!special.shouldCreateParticle || special.tintParticleWhenCreated ||
        !special.shouldSetParticleOffset)
        return 5;

    // Particle creation failure does not suppress the offset write: the plan
    // requests the write independently of the eventual create result.
    return 0;
}
