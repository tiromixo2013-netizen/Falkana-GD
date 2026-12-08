#include "Gd22VisualEffectManifest.h"

#include <cassert>
#include <cstddef>

int main() {
    using namespace falkana::gameplay;

    static_assert(kGd22VisualFeatureManifest.size() ==
                  static_cast<std::size_t>(Gd22VisualFeature::Count));
    static_assert(!gd22VisualFeatureIsRuntimeReady(Gd22VisualFeature::ColorChannels));
    static_assert(!gd22VisualFeatureIsRuntimeReady(Gd22VisualFeature::GlowAndShaderEffects));

    for (std::size_t i = 0; i < kGd22VisualFeatureManifest.size(); ++i) {
        const auto feature = static_cast<Gd22VisualFeature>(i);
        const auto& record = gd22VisualFeatureRecord(feature);
        assert(static_cast<std::size_t>(record.feature) == i);
        assert(!record.evidence.empty());
        assert(!gd22VisualFeatureIsRuntimeReady(feature));
    }

    assert(gd22VisualFeatureRecord(Gd22VisualFeature::SpriteAtlasLookup).state ==
           Gd22VisualFeatureState::PartialAssetOrMetadataSupport);
    assert(gd22VisualFeatureRecord(Gd22VisualFeature::ToggleAndSpawn).state ==
           Gd22VisualFeatureState::LogicScaffoldOnly);
    assert(gd22VisualFeatureRecord(Gd22VisualFeature::ParticleSystems).state ==
           Gd22VisualFeatureState::NotImplemented);
    return 0;
}
