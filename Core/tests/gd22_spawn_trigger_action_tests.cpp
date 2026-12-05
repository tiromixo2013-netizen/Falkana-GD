#include "Gd22SpawnTriggerAction.h"

#include <cassert>
#include <cmath>
#include <limits>

int main() {
    using namespace falkana::gameplay;

    {
        Gd22SpawnTriggerActionState action{};
        action.durationAt8 = 1.0;
        action.elapsedAt16 = 0.25;
        gd22SpawnTriggerStep(action, 0.5F);
        assert(action.elapsedAt16 == 0.75);
        assert(action.finishedAt0 == 0);
        assert(!gd22SpawnTriggerIsFinished(action));
        gd22SpawnTriggerStep(action, 0.25F);
        assert(action.elapsedAt16 == 1.0);
        assert(action.finishedAt0 == 1);
        assert(gd22SpawnTriggerIsFinished(action));
    }

    {
        Gd22SpawnTriggerActionState action{};
        action.durationAt8 = 0.5;
        action.elapsedAt16 = 0.25;
        gd22SpawnTriggerStep(action, 1.0F);
        assert(action.elapsedAt16 == 1.25);
        assert(gd22SpawnTriggerIsFinished(action));
        // Finished action is inert on later steps.
        gd22SpawnTriggerStep(action, 10.0F);
        assert(action.elapsedAt16 == 1.25);
    }

    {
        Gd22SpawnTriggerActionState action{};
        action.durationAt8 = 1.0;
        action.elapsedAt16 = 0.25;
        action.skipAt1 = 1;
        gd22SpawnTriggerStep(action, 0.5F);
        assert(action.elapsedAt16 == 0.25);
        assert(action.finishedAt0 == 0);
    }

    {
        Gd22SpawnTriggerActionState action{};
        action.finishedAt0 = 1;
        action.durationAt8 = 1.0;
        action.elapsedAt16 = 0.25;
        gd22SpawnTriggerStep(action, 0.5F);
        assert(action.elapsedAt16 == 0.25);
        assert(gd22SpawnTriggerIsFinished(action));
    }

    {
        Gd22SpawnTriggerActionState action{};
        action.durationAt8 = 0.0;
        gd22SpawnTriggerStep(action, 0.0F);
        assert(action.elapsedAt16 == 0.0);
        assert(gd22SpawnTriggerIsFinished(action));
    }

    {
        Gd22SpawnTriggerActionState action{};
        action.durationAt8 = 1.0;
        action.elapsedAt16 = 0.0;
        gd22SpawnTriggerStep(action, std::numeric_limits<float>::quiet_NaN());
        assert(std::isnan(action.elapsedAt16));
        assert(action.finishedAt0 == 0);
    }
    {
        Gd22SpawnTriggerActionState actions[3]{};
        actions[0].durationAt8 = 0.5;
        actions[1].durationAt8 = 2.0;
        actions[2].durationAt8 = 0.25;
        actions[2].skipAt1 = 1;
        std::size_t finished[3]{};
        Gd22SpawnTriggerQueueStepResult result{};
        const bool stepped = gd22StepSpawnTriggerQueue(
            std::span<Gd22SpawnTriggerActionState>(actions),
            1.0F, std::span<std::size_t>(finished), result);
        assert(stepped);
        assert(result.finishedCount == 1);
        assert(finished[0] == 0);
        assert(actions[0].elapsedAt16 == 1.0);
        assert(actions[1].elapsedAt16 == 1.0);
        assert(actions[2].elapsedAt16 == 0.0);
    }

    {
        Gd22SpawnTriggerActionState actions[1]{};
        actions[0].durationAt8 = 1.0;
        std::size_t noCapacity[0]{};
        Gd22SpawnTriggerQueueStepResult result{};
        const bool stepped = gd22StepSpawnTriggerQueue(
            std::span<Gd22SpawnTriggerActionState>(actions),
            1.0F, std::span<std::size_t>(noCapacity), result);
        assert(!stepped);
        assert(actions[0].elapsedAt16 == 0.0);
        assert(result.finishedCount == 0);
    }

    return 0;
}
