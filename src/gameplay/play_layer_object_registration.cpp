#include "falkana/gameplay/play_layer_object_registration.hpp"

#include <algorithm>

namespace falkana::gameplay {
namespace {

template <class Callback, class... Args>
void invoke(const Callback& callback, Args&&... args) {
    if (callback) callback(static_cast<Args&&>(args)...);
}

} // namespace

bool registerPlayLayerObject(
    const PlayLayerObjectRegistrationInput& input,
    PlayLayerObjectRegistryState& state,
    const PlayLayerObjectRegistrationCallbacks& callbacks) {
    if (input.objectHandle == 0) return false;
    if (input.sectionInsertion &&
        (!state.sectionIndex || !state.sectionIndex->add(*input.sectionInsertion)))
        return false;

    if (input.classType == 0x19)
        invoke(callbacks.determineSlopeDirection, input.objectHandle);
    else
        invoke(callbacks.updateOrientation, input.objectHandle);

    invoke(callbacks.refreshObjectState, input.objectHandle);

    if (!state.maximumGameplayX || input.maximumXCandidate > *state.maximumGameplayX)
        state.maximumGameplayX = input.maximumXCandidate;

    const bool registerInLookup =
        !input.isSettingsObject &&
        (input.classType != 0x14 ||
         input.classType14SpecialCondition ||
         input.objectId == 0x80f);
    if (registerInLookup)
        invoke(callbacks.registerObjectInLookup, input.objectHandle);
    else
        invoke(callbacks.markObjectUnindexed, input.objectHandle);

    state.allObjects.push_back(input.objectHandle);
    invoke(callbacks.addToGroups, input.objectHandle);

    if (input.objectId == 0x64f) {
        state.counterObjects.push_back(input.objectHandle);
        invoke(callbacks.addObjectCounter, input.objectHandle);
    } else if (input.classType == 0x1e || input.classType == 0x1f) {
        state.startObjects.push_back(input.objectHandle);
    }

    invoke(callbacks.resolveActiveColor,
           input.objectHandle, input.mainColorMode, true);
    if (input.hasSecondaryColor) {
        invoke(callbacks.resolveActiveColor,
               input.objectHandle, input.secondaryColorMode, false);
    }

    if (input.specialArrayEnabled) {
        const bool include = (!input.specialArrayGuardA &&
                              !input.specialArrayGuardB) ||
                             input.specialArrayVirtualGate;
        if (include) state.specialObjects.push_back(input.objectHandle);
    }

    if (input.clearObjectFlagForRunMode)
        invoke(callbacks.clearRunModeObjectFlag, input.objectHandle);

    invoke(callbacks.processSpecialPresentation, input.objectHandle);

    if (input.isSpeedObject && input.speedRegistrationFlag) {
        invoke(callbacks.updateSpeedModifier, input.objectHandle);
        state.speedObjects.push_back(input.objectHandle);
    }

    return true;
}

bool removePlayLayerObject(
    PlayLayerObjectRegistryState& state, std::uint64_t logicalHandle) noexcept {
    const auto found = std::find_if(
        state.logicalObjects.begin(), state.logicalObjects.end(),
        [logicalHandle](const LogicalGameObjectState& object) {
            return object.handle == logicalHandle;
        });
    if (found == state.logicalObjects.end()) return false;

    if (found->sectionObjectId && state.sectionIndex)
        (void)state.sectionIndex->remove(*found->sectionObjectId);

    const auto eraseHandle = [logicalHandle](std::vector<std::uint64_t>& handles) {
        handles.erase(std::remove(handles.begin(), handles.end(), logicalHandle),
                      handles.end());
    };
    eraseHandle(state.allObjects);
    eraseHandle(state.startObjects);
    eraseHandle(state.counterObjects);
    eraseHandle(state.specialObjects);
    eraseHandle(state.speedObjects);
    state.logicalObjects.erase(found);

    state.maximumGameplayX.reset();
    for (const auto& object : state.logicalObjects) {
        if (!state.maximumGameplayX ||
            object.maximumXCandidate > *state.maximumGameplayX)
            state.maximumGameplayX = object.maximumXCandidate;
    }
    return true;
}

bool removePlayLayerObjectFromSections(
    PlayLayerObjectRegistryState& state, SectionObjectId objectId) noexcept {
    return state.sectionIndex && state.sectionIndex->remove(objectId);
}

bool updatePlayLayerObjectSection(
    PlayLayerObjectRegistryState& state, SectionObjectId objectId,
    SectionCoordinate computedSection) {
    if (!state.sectionIndex) return false;
    const auto membership = state.sectionIndex->membership(objectId);
    if (!membership) return false;
    return state.sectionIndex->relocate(objectId, computedSection);
}

} // namespace falkana::gameplay
