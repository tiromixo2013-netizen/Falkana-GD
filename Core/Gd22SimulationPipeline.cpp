#include "Gd22SimulationPipeline.h"

namespace falkana::core {

void Gd22SimulationPipeline::run(const PhaseCallbacks& callbacks) {
    for (std::size_t i = 0; i < phaseCount; ++i) {
        if (callbacks[i]) callbacks[i]();
    }
}

} // namespace falkana::core
