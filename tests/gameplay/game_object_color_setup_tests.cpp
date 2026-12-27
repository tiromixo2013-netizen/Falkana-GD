#include "falkana/gameplay/game_object_color_setup.hpp"
#include "falkana/gameplay/game_object_factory_transform.hpp"

#include <array>
#include <cassert>
#include <string>

using namespace falkana::gameplay;

int main() {
    const auto& lookup = kGameObjectLegacyColorSelectorLookup;

    assert(kGameObjectFactoryDefaultY == 90.0F);
    assert(kGameObjectFactoryYOffset == 0.0F);

    const auto normalFields = decodeGameObjectRecordCommonFields(
        parseObjectRecord("21,7,22,8").fields);
    const auto normal = planGameObjectColorSetup(normalFields, lookup, true, true);
    assert(normal.assignments.size() == 2);
    assert(normal.assignments[0].target == GameObjectColorTarget::base);
    assert(normal.assignments[0].colorId == 7);
    assert(!normal.assignments[0].fromLegacySelector);
    assert(normal.assignments[1].target == GameObjectColorTarget::detail);
    assert(normal.assignments[1].colorId == 8);

    const auto clampedFields = decodeGameObjectRecordCommonFields(
        parseObjectRecord("21,-5,22,1102").fields);
    const auto clamped = planGameObjectColorSetup(clampedFields, lookup, true, true);
    assert(clamped.assignments.size() == 1);
    assert(clamped.assignments[0].target == GameObjectColorTarget::detail);
    assert(clamped.assignments[0].colorId == 1101);

    const auto selectorFields = decodeGameObjectRecordCommonFields(
        parseObjectRecord("19,2,21,7,22,8").fields);
    constexpr std::array<int, 8> expectedSelectorValues{
        1005, 1006, 1, 2, 1007, 3, 4, 1003
    };
    for (std::size_t index = 0; index < expectedSelectorValues.size(); ++index) {
        const auto fields = decodeGameObjectRecordCommonFields(
            parseObjectRecord("19," + std::to_string(index + 1)).fields);
        const auto plan = planGameObjectColorSetup(fields, lookup, true, true);
        assert(plan.assignments.size() == 1);
        assert(plan.assignments[0].target == GameObjectColorTarget::detail);
        assert(plan.assignments[0].colorId == expectedSelectorValues[index]);
        assert(plan.assignments[0].fromLegacySelector);
    }
    const auto selector = planGameObjectColorSetup(selectorFields, lookup, true, true);
    assert(selector.assignments.size() == 1);
    assert(selector.assignments[0].target == GameObjectColorTarget::detail);
    assert(selector.assignments[0].colorId == 1006);
    assert(selector.assignments[0].fromLegacySelector);

    const auto baseFallback = planGameObjectColorSetup(
        selectorFields, lookup, true, false);
    assert(baseFallback.assignments.size() == 1);
    assert(baseFallback.assignments[0].target == GameObjectColorTarget::base);

    const auto zeroSelectorValue = decodeGameObjectRecordCommonFields(
        parseObjectRecord("19,3").fields);
    const std::array<int, 8> zeroEntryLookup{1005, 1006, 0, 2, 1007, 3, 4, 1003};
    assert(planGameObjectColorSetup(zeroSelectorValue, zeroEntryLookup, true, true)
               .assignments.empty());

    const auto invalidSelector = decodeGameObjectRecordCommonFields(
        parseObjectRecord("19,9,21,7").fields);
    assert(planGameObjectColorSetup(invalidSelector, lookup, true, true)
               .assignments.empty());

    const std::array<int, 8> negativeLookup{0, -12, 0, 0, 0, 0, 0, 0};
    const auto negativeSelector = decodeGameObjectRecordCommonFields(
        parseObjectRecord("19,2").fields);
    const auto negative = planGameObjectColorSetup(
        negativeSelector, negativeLookup, true, false);
    assert(negative.assignments.size() == 1);
    assert(negative.assignments[0].colorId == 0);
    assert(negative.assignments[0].fromLegacySelector);

    return 0;
}
