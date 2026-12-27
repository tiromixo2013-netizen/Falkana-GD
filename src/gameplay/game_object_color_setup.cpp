#include "falkana/gameplay/game_object_color_setup.hpp"

namespace falkana::gameplay {
namespace {

int clampSerializedColorId(int value) {
    if (value < 0) return 0;
    if (value >= 0x44d) return 0x44d;
    return value;
}

} // namespace

GameObjectColorSetupPlan planGameObjectColorSetup(
    const GameObjectRecordCommonFields& fields,
    const std::array<int, 8>& selectorLookup,
    bool hasBaseColorTarget,
    bool hasDetailColorTarget) {
    GameObjectColorSetupPlan plan;
    const auto appendHSV = [&](GameObjectColorTarget target,
                               bool enabled,
                               bool hasTarget,
                               const std::optional<std::string>& serialized) {
        if (!enabled || !hasTarget)
            return;
        if (!serialized) {
            plan.unresolvedHSVFallbacks.push_back(target);
            return;
        }
        const auto parsed = parseHSVFromString(*serialized);
        if (!isDefaultHSVFromStringResult(parsed))
            plan.hsvAssignments.push_back({target, parsed});
    };
    const auto appendAllHSV = [&]() {
        appendHSV(GameObjectColorTarget::base,
                  fields.baseUsesHSV.value_or(false),
                  hasBaseColorTarget,
                  fields.baseHSV);
        appendHSV(GameObjectColorTarget::detail,
                  fields.detailUsesHSV.value_or(false),
                  hasDetailColorTarget,
                  fields.detailHSV);
    };

    const int selector = fields.legacyColorSelector.value_or(0);
    if (selector == 0) {
        if (hasBaseColorTarget && fields.baseColorId) {
            const int colorId = clampSerializedColorId(*fields.baseColorId);
            if (colorId != 0)
                plan.assignments.push_back({GameObjectColorTarget::base, colorId, false});
        }
        if (hasDetailColorTarget && fields.detailColorId) {
            const int colorId = clampSerializedColorId(*fields.detailColorId);
            if (colorId != 0)
                plan.assignments.push_back({GameObjectColorTarget::detail, colorId, false});
        }
        appendAllHSV();
        return plan;
    }

    if (selector >= 1 && selector <= static_cast<int>(selectorLookup.size())) {
        const int mappedColorId = selectorLookup[static_cast<std::size_t>(selector - 1)];
        if (mappedColorId != 0) {
            if (hasDetailColorTarget) {
                plan.assignments.push_back({
                    GameObjectColorTarget::detail,
                    mappedColorId < 0 ? 0 : mappedColorId,
                    true
                });
            } else if (hasBaseColorTarget) {
                plan.assignments.push_back({
                    GameObjectColorTarget::base,
                    mappedColorId < 0 ? 0 : mappedColorId,
                    true
                });
            }
        }
    }

    // HSV property gates are independent of the legacy color-selector branch.
    appendAllHSV();
    return plan;
}

} // namespace falkana::gameplay
