#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

namespace falkana::gameplay {

// Auditable boundary between original 2.2081 assets and the replacement
// runtime. "AssetInventoryKnown" never means that an effect is executable.
enum class Gd22VisualFeature : std::uint8_t {
    SpriteAtlasLookup,
    ColorChannels,
    ColorTriggers,
    PulseAndAlpha,
    ToggleAndSpawn,
    ParticleSystems,
    GlowAndShaderEffects,
    CameraEffects,
    BackgroundParallax,
    ObjectAnimation,
    Count
};

enum class Gd22VisualFeatureState : std::uint8_t {
    PartialAssetOrMetadataSupport,
    LogicScaffoldOnly,
    NotImplemented,
    RuntimeIntegrated
};

struct Gd22VisualFeatureRecord {
    Gd22VisualFeature feature;
    Gd22VisualFeatureState state;
    std::string_view evidence;
};

inline constexpr std::array<Gd22VisualFeatureRecord,
    static_cast<std::size_t>(Gd22VisualFeature::Count)> kGd22VisualFeatureManifest{{
    {Gd22VisualFeature::SpriteAtlasLookup,
     Gd22VisualFeatureState::PartialAssetOrMetadataSupport,
     "GdObjectSpriteCatalog maps a limited set of object IDs to original atlas frames."},
    {Gd22VisualFeature::ColorChannels,
     Gd22VisualFeatureState::NotImplemented,
     "No channel state owner, blending rules, or render binding is present."},
    {Gd22VisualFeature::ColorTriggers,
     Gd22VisualFeatureState::NotImplemented,
     "TriggerDispatcher classifies some gameplay triggers but does not execute color changes."},
    {Gd22VisualFeature::PulseAndAlpha,
     Gd22VisualFeatureState::NotImplemented,
     "No pulse/alpha timeline or sprite uniform integration is present."},
    {Gd22VisualFeature::ToggleAndSpawn,
     Gd22VisualFeatureState::LogicScaffoldOnly,
     "Trigger ordering/activation helpers exist; original trigger action semantics are not wired."},
    {Gd22VisualFeature::ParticleSystems,
     Gd22VisualFeatureState::NotImplemented,
     "No original particle emitter/runtime implementation is connected."},
    {Gd22VisualFeature::GlowAndShaderEffects,
     Gd22VisualFeatureState::NotImplemented,
     "TemporalAuxiliaryShader is for motion/depth auxiliary output, not GD glow/effect shaders."},
    {Gd22VisualFeature::CameraEffects,
     Gd22VisualFeatureState::NotImplemented,
     "No camera effect controller or original camera-trigger execution is connected."},
    {Gd22VisualFeature::BackgroundParallax,
     Gd22VisualFeatureState::NotImplemented,
     "No parallax/background layer runtime is connected."},
    {Gd22VisualFeature::ObjectAnimation,
     Gd22VisualFeatureState::NotImplemented,
     "Original animation resources are inventoried, but no object animation runtime is connected."}
}};

constexpr const Gd22VisualFeatureRecord& gd22VisualFeatureRecord(
    Gd22VisualFeature feature) noexcept {
    return kGd22VisualFeatureManifest[static_cast<std::size_t>(feature)];
}

constexpr bool gd22VisualFeatureIsRuntimeReady(
    Gd22VisualFeature feature) noexcept {
    return gd22VisualFeatureRecord(feature).state ==
           Gd22VisualFeatureState::RuntimeIntegrated;
}

} // namespace falkana::gameplay
