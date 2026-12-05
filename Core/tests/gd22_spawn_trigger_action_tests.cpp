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
    return 0;
}
