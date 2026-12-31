#include "AxmolCoinEffectAdapter.h"

#include <string_view>

namespace {
struct FakeParticle final : falkana::engine::CoinParticle {
    falkana::engine::CoinParticleColor start{0.2f, 0.3f, 0.4f, 0.7f};
    falkana::engine::CoinParticleColor end{0.6f, 0.7f, 0.8f, 0.35f};
    int startWrites{0}, endWrites{0};
    falkana::engine::CoinParticleColor startColor() const override { return start; }
    void setStartColor(falkana::engine::CoinParticleColor c) override { start=c; ++startWrites; }
    falkana::engine::CoinParticleColor endColor() const override { return end; }
    void setEndColor(falkana::engine::CoinParticleColor c) override { end=c; ++endWrites; }
};
struct FakeBackend final : falkana::engine::CoinEffectBackend {
    bool unique{false}, particleAvailable{true};
    int queries{0}, cacheWrites{0}, creates{0}, offsets{0};
    bool cached{false};
    int objectType{-1}, tag{-1}, positionType{-1};
    std::string_view plist{};
    float offsetX{99}, offsetY{99};
    FakeParticle particle;
    bool hasUniqueCoin() override { ++queries; return unique; }
    void cacheUniqueCoinResult(bool value) override { ++cacheWrites; cached=value; }
    falkana::engine::CoinParticle* createAndAddParticle(
        int type, const char* name, int t, int p) override {
        ++creates; objectType=type; plist=name; tag=t; positionType=p;
        return particleAvailable ? &particle : nullptr;
    }
    void setParticleOffset(float x, float y) override {
        ++offsets; offsetX=x; offsetY=y;
    }
};
}

int main() {
    using falkana::engine::AxmolCoinEffectAdapter;

    FakeBackend editor;
    AxmolCoinEffectAdapter::update(true, 7, 100, editor);
    if (editor.queries || editor.cacheWrites || editor.creates || editor.offsets) return 1;

    FakeBackend unique;
    unique.unique = true;
    AxmolCoinEffectAdapter::update(false, 7, 100, unique);
    if (unique.queries != 1 || unique.cacheWrites != 1 || !unique.cached ||
        unique.creates || unique.offsets) return 2;

    FakeBackend normal;
    AxmolCoinEffectAdapter::update(false, 0x123, 100, normal);
    if (normal.queries != 1 || normal.cacheWrites != 1 || normal.cached ||
        normal.creates != 1 || normal.offsets != 1) return 3;
    if (normal.objectType != 0x123 || normal.plist != "coinEffect.plist" ||
        normal.tag != 0 || normal.positionType != 2) return 4;
    if (normal.particle.start.r != 1 || normal.particle.start.g != 1 ||
        normal.particle.start.b != 1 || normal.particle.start.a != 0.7f) return 5;
    if (normal.particle.end.r != 0.5f || normal.particle.end.g != 0.5f ||
        normal.particle.end.b != 0.5f || normal.particle.end.a != 0.35f) return 6;
    if (normal.offsetX != 0 || normal.offsetY != -19) return 7;

    FakeBackend special;
    AxmolCoinEffectAdapter::update(false, 5, 0x8e, special);
    if (special.particle.startWrites || special.particle.endWrites ||
        special.creates != 1 || special.offsets != 1) return 8;

    FakeBackend noParticle;
    noParticle.particleAvailable = false;
    AxmolCoinEffectAdapter::update(false, 5, 100, noParticle);
    if (noParticle.creates != 1 || noParticle.offsets != 1) return 9;
    return 0;
}
