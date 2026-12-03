#include "Gd22SimulationPipeline.h"

#include <vector>

int main() {
    using falkana::core::Gd22Phase;
    using falkana::core::Gd22SimulationPipeline;

    std::vector<std::size_t> executed;
    Gd22SimulationPipeline::PhaseCallbacks callbacks{};
    for (std::size_t i = 0; i < callbacks.size(); ++i) {
        callbacks[i] = [&, i] { executed.push_back(i); };
    }

    Gd22SimulationPipeline::run(callbacks);
    if (executed.size() != Gd22SimulationPipeline::phaseCount) return 1;
    for (std::size_t i = 0; i < executed.size(); ++i) {
        if (executed[i] != i) return 2;
    }

    callbacks[3] = {};
    executed.clear();
    Gd22SimulationPipeline::run(callbacks);
    if (executed.size() != Gd22SimulationPipeline::phaseCount - 1) return 3;
    for (const auto index : executed) {
        if (index == 3) return 4;
    }

    if (Gd22SimulationPipeline::order.front() != Gd22Phase::SpawnTriggers ||
        Gd22SimulationPipeline::order.back() != Gd22Phase::Snapshots) return 5;
    return 0;
}
