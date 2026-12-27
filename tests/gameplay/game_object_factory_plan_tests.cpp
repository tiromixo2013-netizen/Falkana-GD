#include "falkana/gameplay/game_object_factory_plan.hpp"

#include <cassert>

using namespace falkana::gameplay;

int main() {
    const auto missing = planGameObjectFromRecord(
        "2,10,3,20", kGameObjectLegacyColorSelectorLookup, false, true, true);
    assert(missing.status == GameObjectFactoryPlanStatus::missingObjectId);

    const auto filtered = planGameObjectFromRecord(
        "1,915,103,1,2,10,3,20", kGameObjectLegacyColorSelectorLookup,
        true, true, true);
    assert(filtered.status == GameObjectFactoryPlanStatus::filteredHighDetail);
    assert(filtered.serializedObjectId == 915);

    const auto ready = planGameObjectFromRecord(
        "1,0x68,2,12.5,3,-40,4,1,5,0,6,45,19,0,21,7,22,8,41,1,43,1a2a3a1a0a1",
        kGameObjectLegacyColorSelectorLookup, false, true, true);
    assert(ready.status == GameObjectFactoryPlanStatus::ready);
    assert(ready.serializedObjectId == 0); // atoi-style conversion of "0x68"
    assert(ready.factoryKey == 0);
    assert(ready.transform.x == 12.5F);
    assert(ready.transform.y == -40.0F);
    assert(ready.transform.flipX && !ready.transform.flipY);
    assert(ready.transform.rotation == 45.0F);
    assert(ready.colors.assignments.size() == 2);
    assert(ready.colors.hsvAssignments.size() == 1);

    const auto remapped = planGameObjectFromRecord(
        "1,104,2,3,3,4", kGameObjectLegacyColorSelectorLookup,
        false, false, false);
    assert(remapped.status == GameObjectFactoryPlanStatus::ready);
    assert(remapped.serializedObjectId == 104);
    assert(remapped.factoryKey == 0x393);

    return 0;
}
