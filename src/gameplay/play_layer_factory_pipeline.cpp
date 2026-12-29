#include "falkana/gameplay/play_layer_factory_pipeline.hpp"

#include <utility>

namespace falkana::gameplay {

PlayLayerFactoryResult createAndRegisterPlayLayerObject(
    std::string_view serializedRecord,
    const std::array<int, 8>& selectorLookup,
    bool param4,
    bool hasBaseColorTarget,
    bool hasDetailColorTarget,
    const PlayLayerFactoryCallbacks& factory,
    PlayLayerObjectRegistryState& registry,
    const PlayLayerObjectRegistrationCallbacks& registration) {
    PlayLayerFactoryResult result;
    result.plan = planGameObjectFromRecord(
        serializedRecord, selectorLookup, param4,
        hasBaseColorTarget, hasDetailColorTarget);

    if (result.plan.status == GameObjectFactoryPlanStatus::missingObjectId) {
        result.status = PlayLayerFactoryResultStatus::missingObjectId;
        return result;
    }
    if (result.plan.status == GameObjectFactoryPlanStatus::filteredHighDetail) {
        result.status = PlayLayerFactoryResultStatus::filteredHighDetail;
        return result;
    }
    if (!factory.instantiate) {
        result.status = PlayLayerFactoryResultStatus::instantiationFailed;
        return result;
    }

    const auto created = factory.instantiate(result.plan);
    if (!created || created->registration.objectHandle == 0) {
        result.status = PlayLayerFactoryResultStatus::instantiationFailed;
        return result;
    }

    if (!registerPlayLayerObject(created->registration, registry, registration)) {
        result.status = PlayLayerFactoryResultStatus::instantiationFailed;
        return result;
    }

    // Persist the logical object independently of its Axmol presentation.
    // The opaque handle is supplied by the runtime factory and is never
    // interpreted here as a renderer or scene-node pointer.
    LogicalGameObjectState logical;
    logical.handle = created->registration.objectHandle;
    logical.serializedObjectId = result.plan.serializedObjectId;
    logical.factoryKey = result.plan.factoryKey;
    logical.serializedFields = result.plan.fields;
    logical.transform = result.plan.transform;
    logical.colors = result.plan.colors;
    registry.logicalObjects.push_back(std::move(logical));

    result.status = PlayLayerFactoryResultStatus::registered;
    return result;
}

} // namespace falkana::gameplay
