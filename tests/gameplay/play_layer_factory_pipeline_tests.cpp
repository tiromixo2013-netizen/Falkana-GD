#include "falkana/gameplay/play_layer_factory_pipeline.hpp"

#include <cassert>

using namespace falkana::gameplay;

int main() {
    PlayLayerObjectRegistryState registry;
    PlayLayerObjectRegistrationCallbacks registration;
    int instantiated = 0;
    int groupAdds = 0;
    registration.addToGroups = [&](std::uint64_t) { ++groupAdds; };
    registration.refreshObjectState = [&](std::uint64_t handle) {
        const auto* logical = findLogicalGameObject(registry.logicalObjects, handle);
        assert(logical != nullptr);
        assert(logical->serializedObjectId == 104);
    };

    PlayLayerFactoryCallbacks factory;
    factory.instantiate = [&](const GameObjectFactoryPlan& plan)
        -> std::optional<PlayLayerFactoryCreatedObject> {
        ++instantiated;
        assert(plan.status == GameObjectFactoryPlanStatus::ready);
        assert(plan.factoryKey == 0x393);
        PlayLayerFactoryCreatedObject created;
        created.registration.objectHandle = 42;
        created.registration.objectId = plan.serializedObjectId;
        created.registration.classType = 0;
        created.registration.maximumXCandidate = plan.transform.x;
        return created;
    };

    const auto ready = createAndRegisterPlayLayerObject(
        "1,104,2,12.5,3,20", kGameObjectLegacyColorSelectorLookup,
        false, false, false, factory, registry, registration);
    assert(ready.status == PlayLayerFactoryResultStatus::registered);
    assert(instantiated == 1);
    assert(groupAdds == 1);
    assert(registry.allObjects.size() == 1);
    assert(registry.allObjects.front() == 42);
    assert(registry.logicalObjects.size() == 1);
    assert(registry.logicalObjects.front().handle == 42);
    assert(registry.logicalObjects.front().serializedObjectId == 104);
    assert(registry.logicalObjects.front().factoryKey == 0x393);
    assert(registry.logicalObjects.front().transform.x == 12.5F);
    assert(registry.logicalObjects.front().serializedFields.x == 12.5F);
    assert(registry.maximumGameplayX && *registry.maximumGameplayX == 12.5F);

    const auto filtered = createAndRegisterPlayLayerObject(
        "1,915,103,1", kGameObjectLegacyColorSelectorLookup,
        true, false, false, factory, registry, registration);
    assert(filtered.status == PlayLayerFactoryResultStatus::filteredHighDetail);
    assert(instantiated == 1);
    assert(registry.allObjects.size() == 1);
    assert(registry.logicalObjects.size() == 1);

    const auto missing = createAndRegisterPlayLayerObject(
        "2,12,3,20", kGameObjectLegacyColorSelectorLookup,
        false, false, false, factory, registry, registration);
    assert(missing.status == PlayLayerFactoryResultStatus::missingObjectId);
    assert(instantiated == 1);

    factory.instantiate = [](const GameObjectFactoryPlan&)
        -> std::optional<PlayLayerFactoryCreatedObject> { return std::nullopt; };
    const auto failed = createAndRegisterPlayLayerObject(
        "1,104", kGameObjectLegacyColorSelectorLookup,
        false, false, false, factory, registry, registration);
    assert(failed.status == PlayLayerFactoryResultStatus::instantiationFailed);
    assert(registry.allObjects.size() == 1);
    assert(registry.logicalObjects.size() == 1);
    return 0;
}
