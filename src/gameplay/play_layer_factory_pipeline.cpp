#include "falkana/gameplay/play_layer_factory_pipeline.hpp"

#include <limits>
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
    if (!factory.instantiate || registry.nextLogicalObjectHandle == 0) {
        result.status = PlayLayerFactoryResultStatus::instantiationFailed;
        return result;
    }

    // Allocate from the PlayLayer-owned monotonic identity space before creating
    // any visual. Failed instantiation burns the ID so it can never alias a
    // stale callback or a visual that was detached and later recreated.
    const std::uint64_t logicalHandle = registry.nextLogicalObjectHandle;
    registry.nextLogicalObjectHandle =
        logicalHandle == std::numeric_limits<std::uint64_t>::max()
            ? 0
            : logicalHandle + 1;
    result.logicalHandle = logicalHandle;

    const auto created = factory.instantiate(result.plan, logicalHandle);
    if (!created) {
        result.status = PlayLayerFactoryResultStatus::instantiationFailed;
        return result;
    }

    auto registrationInput = created->registration;
    // The adapter may return presentation data, but logical identity belongs
    // exclusively to this registry and is never accepted from a Sprite pointer.
    registrationInput.objectHandle = logicalHandle;

    LogicalGameObjectState logical;
    logical.handle = logicalHandle;
    logical.serializedObjectId = result.plan.serializedObjectId;
    logical.factoryKey = result.plan.factoryKey;
    logical.serializedFields = result.plan.fields;
    logical.transform = result.plan.transform;
    logical.colors = result.plan.colors;
    registry.logicalObjects.push_back(std::move(logical));

    if (!registerPlayLayerObject(registrationInput, registry, registration)) {
        registry.logicalObjects.pop_back();
        result.status = PlayLayerFactoryResultStatus::instantiationFailed;
        return result;
    }

    result.status = PlayLayerFactoryResultStatus::registered;
    return result;
}

} // namespace falkana::gameplay
