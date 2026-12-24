#pragma once

#include "axmol/scene/Scene.h"
#include "axmol/2d/Label.h"
#include "GdLevelSpatialIndex.h"
#include "GdLevelDocument.h"
#include "Gd22GameplayAdapterBundle.h"
#include "Gd22SimulationPipeline.h"

#include <cstddef>
#include <memory>
#include <vector>

namespace falkana::engine {

class Gd22AxmolRuntime;

// Original-content render scene. Owns a persistent spatial index over the
// decoded level so gameplay can query off-screen collision candidates.
class AxmolGdLevelScene final : public ax::Scene {
public:
    bool init() override;
    void update(float delta) override;
    CREATE_FUNC(AxmolGdLevelScene);

    // The scene owns the Axmol runtime node. Gameplay callbacks remain unset until
    // verified RobTop adapters are connected; an empty runtime never advances simulation.
    Gd22AxmolRuntime* runtime() const noexcept { return _runtime; }

    // Atomically attach the verified BaseGameLayer/PlayerObject phase adapter.
    // Partial callback sets are rejected so the scene cannot advance a fake frame.
    bool installGameplayPhaseCallbacks(
        core::Gd22SimulationPipeline::PhaseCallbacks callbacks);
    bool hasCompleteGameplayAdapter() const noexcept;
    bool installGameplayAdapters(gameplay::Gd22GameplayAdapterBundle::Providers providers);
    const gameplay::GdLevelDocument* levelDocument() const noexcept {
        return _levelDocument.get();
    }

    bool queryCollisionCandidates(double playerWorldX,
                                  double collisionBehind,
                                  double collisionAhead,
                                  std::vector<std::size_t>& output) const;
    bool queryCollisionCandidates(const gameplay::Rect& playerBounds,
                                  double sweepDeltaX,
                                  double broadPhasePadding,
                                  double maxObjectReach,
                                  std::vector<std::size_t>& output) const;
    const gameplay::GdLevelSpatialIndex* levelSpatialIndex() const noexcept {
        return _levelSpatialIndex.get();
    }

private:
    std::unique_ptr<gameplay::GdLevelSpatialIndex> _levelSpatialIndex;
    std::unique_ptr<gameplay::GdLevelDocument> _levelDocument;
    Gd22AxmolRuntime* _runtime{nullptr};
    ax::Label* _renderStatsLabel{nullptr};
    std::size_t _renderedSpriteCount{0};
};

} // namespace falkana::engine
