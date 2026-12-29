#include "falkana/gameplay/play_layer_factory_pipeline.hpp"

#include <cassert>
#include <cstdint>
#include <limits>
#include <vector>

using namespace falkana::gameplay;

int main() {
    PlayLayerObjectRegistryState registry;
    GameObjectSectionIndex sectionIndex;
    registry.sectionIndex = &sectionIndex;
    PlayLayerObjectRegistrationCallbacks registration;
    int instantiated = 0;
    int groupAdds = 0;
    std::vector<std::uint64_t> handlesSeenByAdapter;
    std::vector<std::uint64_t> discardedVisuals;
    registration.addToGroups = [&](std::uint64_t) { ++groupAdds; };
    registration.refreshObjectState = [&](std::uint64_t handle) {
        const auto* logical = findLogicalGameObject(registry.logicalObjects, handle);
        assert(logical != nullptr);
        assert(logical->serializedObjectId == 104);
    };

    PlayLayerFactoryCallbacks factory;
    factory.instantiate = [&](const GameObjectFactoryPlan& plan, std::uint64_t handle)
        -> std::optional<PlayLayerFactoryCreatedObject> {
        ++instantiated;
        handlesSeenByAdapter.push_back(handle);
        assert(plan.status == GameObjectFactoryPlanStatus::ready);
        assert(plan.factoryKey == 0x393);
        PlayLayerFactoryCreatedObject created;
        created.registration.objectHandle = 0xDEADBEEF;
        created.registration.objectId = plan.serializedObjectId;
        created.registration.classType = 0;
        created.registration.maximumXCandidate = plan.transform.x;
        created.registration.sectionInsertion = SectionInsertion{104, {0, 0}, false, false, false};
        return created;
    };
    factory.discardVisual = [&](std::uint64_t handle) {
        discardedVisuals.push_back(handle);
    };

    const auto ready = createAndRegisterPlayLayerObject(
        "1,104,2,12.5,3,20", kGameObjectLegacyColorSelectorLookup,
        false, false, false, factory, registry, registration);
    assert(ready.status == PlayLayerFactoryResultStatus::registered);
    assert(ready.logicalHandle == 1);
    assert(instantiated == 1 && groupAdds == 1);
    assert(registry.allObjects.size() == 1 && registry.allObjects.front() == 1);
    assert(registry.logicalObjects.size() == 1);
    assert(registry.logicalObjects.front().handle == 1);
    assert(registry.logicalObjects.front().serializedObjectId == 104);
    assert(registry.logicalObjects.front().factoryKey == 0x393);
    assert(registry.logicalObjects.front().transform.x == 12.5F);
    assert(registry.logicalObjects.front().serializedFields.x == 12.5F);
    assert(registry.maximumGameplayX && *registry.maximumGameplayX == 12.5F);

    const auto filtered = createAndRegisterPlayLayerObject(
        "1,915,103,1", kGameObjectLegacyColorSelectorLookup,
        true, false, false, factory, registry, registration);
    assert(filtered.status == PlayLayerFactoryResultStatus::filteredHighDetail);
    assert(instantiated == 1 && registry.logicalObjects.size() == 1);

    const auto missing = createAndRegisterPlayLayerObject(
        "2,12,3,20", kGameObjectLegacyColorSelectorLookup,
        false, false, false, factory, registry, registration);
    assert(missing.status == PlayLayerFactoryResultStatus::missingObjectId);
    assert(instantiated == 1);

    // A failed instantiate consumes its ID but creates no visual to roll back.
    factory.instantiate = [&](const GameObjectFactoryPlan&, std::uint64_t handle)
        -> std::optional<PlayLayerFactoryCreatedObject> {
        handlesSeenByAdapter.push_back(handle);
        return std::nullopt;
    };
    const auto failed = createAndRegisterPlayLayerObject(
        "1,104", kGameObjectLegacyColorSelectorLookup,
        false, false, false, factory, registry, registration);
    assert(failed.status == PlayLayerFactoryResultStatus::instantiationFailed);
    assert(failed.logicalHandle == 2 && registry.nextLogicalObjectHandle == 3);
    assert(registry.logicalObjects.size() == 1 && discardedVisuals.empty());

    // Registration rejection must discard the already-created visual mapping.
    factory.instantiate = [](const GameObjectFactoryPlan&, std::uint64_t)
        -> std::optional<PlayLayerFactoryCreatedObject> {
        PlayLayerFactoryCreatedObject created;
        created.registration.objectId = 104;
        created.registration.sectionInsertion = SectionInsertion{104, {2, 3}, false, false, false};
        return created;
    };
    const auto rejected = createAndRegisterPlayLayerObject(
        "1,104", kGameObjectLegacyColorSelectorLookup,
        false, false, false, factory, registry, registration);
    assert(rejected.status == PlayLayerFactoryResultStatus::instantiationFailed);
    assert(rejected.logicalHandle == 3);
    assert(registry.logicalObjects.size() == 1);
    assert(discardedVisuals == std::vector<std::uint64_t>{3});

    registry.nextLogicalObjectHandle = std::numeric_limits<std::uint64_t>::max();
    factory.instantiate = [](const GameObjectFactoryPlan&, std::uint64_t handle)
        -> std::optional<PlayLayerFactoryCreatedObject> {
        assert(handle == std::numeric_limits<std::uint64_t>::max());
        return std::nullopt;
    };
    const auto exhausted = createAndRegisterPlayLayerObject(
        "1,104", kGameObjectLegacyColorSelectorLookup,
        false, false, false, factory, registry, registration);
    assert(exhausted.status == PlayLayerFactoryResultStatus::instantiationFailed);
    assert(registry.nextLogicalObjectHandle == 0);
    const auto afterExhaustion = createAndRegisterPlayLayerObject(
        "1,104", kGameObjectLegacyColorSelectorLookup,
        false, false, false, factory, registry, registration);
    assert(afterExhaustion.status == PlayLayerFactoryResultStatus::instantiationFailed);
    assert(afterExhaustion.logicalHandle == 0);
    assert(handlesSeenByAdapter.size() == 2);
    assert(handlesSeenByAdapter[0] == 1 && handlesSeenByAdapter[1] == 2);

    // Removing the logical object clears every PlayLayer registry and its
    // section-index membership, then recomputes the maximum X from survivors.
    assert(sectionIndex.objectCount() == 1);
    assert(removePlayLayerObject(registry, ready.logicalHandle));
    assert(registry.logicalObjects.empty());
    assert(registry.allObjects.empty());
    assert(registry.startObjects.empty());
    assert(registry.counterObjects.empty());
    assert(registry.specialObjects.empty());
    assert(registry.speedObjects.empty());
    assert(sectionIndex.objectCount() == 0);
    assert(!registry.maximumGameplayX);
    assert(!removePlayLayerObject(registry, ready.logicalHandle));
    return 0;
}
