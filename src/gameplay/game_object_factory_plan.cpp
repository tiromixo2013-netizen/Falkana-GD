#include "falkana/gameplay/game_object_factory_plan.hpp"

namespace falkana::gameplay {

GameObjectFactoryPlan planGameObjectFromRecord(
    std::string_view serializedRecord,
    const std::array<int, 8>& selectorLookup,
    bool param4,
    bool hasBaseColorTarget,
    bool hasDetailColorTarget) {
    GameObjectFactoryPlan plan;
    const auto parsed = parseObjectRecord(serializedRecord);
    plan.fields = decodeGameObjectRecordCommonFields(parsed.fields);

    if (!plan.fields.objectId)
        return plan;

    plan.serializedObjectId = *plan.fields.objectId;
    if (!shouldCreateGameObjectRecord(plan.fields, param4)) {
        plan.status = GameObjectFactoryPlanStatus::filteredHighDetail;
        return plan;
    }

    plan.factoryKey = mapSerializedObjectIdToFactoryKey(plan.serializedObjectId);
    plan.transform = resolveGameObjectFactoryTransform(plan.fields);
    plan.colors = planGameObjectColorSetup(
        plan.fields, selectorLookup, hasBaseColorTarget, hasDetailColorTarget);
    plan.status = GameObjectFactoryPlanStatus::ready;
    return plan;
}

} // namespace falkana::gameplay
