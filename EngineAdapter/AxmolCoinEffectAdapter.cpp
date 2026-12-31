#include "AxmolCoinEffectAdapter.h"

namespace falkana::engine {

void AxmolCoinEffectAdapter::update(bool editorEnabled, int objectType,
                                    int objectId, CoinEffectBackend& backend) {
    if (editorEnabled)
        return;

    const bool uniqueCoin = backend.hasUniqueCoin();
    backend.cacheUniqueCoinResult(uniqueCoin);
    if (uniqueCoin)
        return;

    CoinParticle* particle = backend.createAndAddParticle(
        objectType, "coinEffect.plist", 0, 2);

    if (particle && objectId != 0x8e) {
        auto start = particle->startColor();
        start.r = 1.0f;
        start.g = 1.0f;
        start.b = 1.0f;
        particle->setStartColor(start);

        auto end = particle->endColor();
        end.r = 0.5f;
        end.g = 0.5f;
        end.b = 0.5f;
        particle->setEndColor(end);
    }

    // The original binary writes the offset even when particle creation
    // returns null or the special object ID suppresses tint adjustment.
    backend.setParticleOffset(0.0f, -19.0f);
}

} // namespace falkana::engine
