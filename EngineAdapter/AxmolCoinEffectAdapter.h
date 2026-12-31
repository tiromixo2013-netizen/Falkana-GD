#pragma once

#include "Gd22UserCoinEffect.h"

namespace falkana::engine {

// Engine-facing particle contract. A concrete Axmol implementation owns the
// actual ax::ParticleSystem object and translates these calls to Axmol APIs.
// Keeping the particle opaque here prevents Axmol types from leaking into Core.
struct CoinParticleColor {
    float r{1.0f};
    float g{1.0f};
    float b{1.0f};
    float a{1.0f};
};

class CoinParticle {
public:
    virtual ~CoinParticle() = default;
    virtual CoinParticleColor startColor() const = 0;
    virtual void setStartColor(CoinParticleColor color) = 0;
    virtual CoinParticleColor endColor() const = 0;
    virtual void setEndColor(CoinParticleColor color) = 0;
};

class CoinEffectBackend {
public:
    virtual ~CoinEffectBackend() = default;
    virtual bool hasUniqueCoin() = 0;
    virtual void cacheUniqueCoinResult(bool value) = 0;
    virtual CoinParticle* createAndAddParticle(
        int objectType, const char* plist, int tag, int positionTypeRaw) = 0;
    virtual void setParticleOffset(float x, float y) = 0;
};

// Replays the recovered updateUserCoin decision and effect sequence through
// an injected engine backend. No Cocos ABI, CCArray, or binary object overlay.
class AxmolCoinEffectAdapter final {
public:
    static void update(bool editorEnabled, int objectType, int objectId,
                       CoinEffectBackend& backend);
};

} // namespace falkana::engine
