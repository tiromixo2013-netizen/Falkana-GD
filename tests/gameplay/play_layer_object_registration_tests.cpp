#include "falkana/gameplay/play_layer_object_registration.hpp"

#include <cassert>
#include <string>
#include <vector>

using namespace falkana::gameplay;

int main() {
    GameObjectSectionIndex sectionIndex;
    PlayLayerObjectRegistryState state;
    state.sectionIndex = &sectionIndex;
    std::vector<std::string> order;
    PlayLayerObjectRegistrationCallbacks callbacks;
    callbacks.determineSlopeDirection = [&](std::uint64_t) { order.push_back("slope"); };
    callbacks.updateOrientation = [&](std::uint64_t) { order.push_back("orientation"); };
    callbacks.refreshObjectState = [&](std::uint64_t) { order.push_back("refresh"); };
    callbacks.registerObjectInLookup = [&](std::uint64_t) { order.push_back("lookup"); };
    callbacks.markObjectUnindexed = [&](std::uint64_t) { order.push_back("unindexed"); };
    callbacks.addToGroups = [&](std::uint64_t) { order.push_back("groups"); };
    callbacks.addObjectCounter = [&](std::uint64_t) { order.push_back("counter"); };
    callbacks.resolveActiveColor = [&](std::uint64_t, int mode, bool main) {
        order.push_back(main ? "main-color-" + std::to_string(mode)
                             : "detail-color-" + std::to_string(mode));
    };
    callbacks.clearRunModeObjectFlag = [&](std::uint64_t) { order.push_back("clear"); };
    callbacks.processSpecialPresentation = [&](std::uint64_t) { order.push_back("presentation"); };
    callbacks.updateSpeedModifier = [&](std::uint64_t) { order.push_back("speed-mod"); };

    PlayLayerObjectRegistrationInput input;
    input.objectHandle = 101;
    input.objectId = 0x64f;
    input.classType = 0x19;
    input.maximumXCandidate = 250.0f;
    input.hasSecondaryColor = true;
    input.mainColorMode = 2;
    input.secondaryColorMode = 3;
    input.specialArrayEnabled = true;
    input.specialArrayGuardA = true;
    input.specialArrayVirtualGate = true;
    input.clearObjectFlagForRunMode = true;
    input.isSpeedObject = true;
    input.speedRegistrationFlag = true;
    input.sectionInsertion = SectionInsertion{101, {4, 9}, false, false, false};

    assert(registerPlayLayerObject(input, state, callbacks));
    assert(state.allObjects == std::vector<std::uint64_t>{101});
    assert(state.counterObjects == std::vector<std::uint64_t>{101});
    assert(state.specialObjects == std::vector<std::uint64_t>{101});
    assert(state.speedObjects == std::vector<std::uint64_t>{101});
    assert(state.startObjects.empty());
    const std::vector<SectionObjectId> initialSectionObjects{101};
    assert(sectionIndex.primary({4, 9}) == initialSectionObjects);
    assert(state.maximumGameplayX == 250.0f);
    const std::vector<std::string> expected{
        "slope", "refresh", "lookup", "groups", "counter",
        "main-color-2", "detail-color-3", "clear",
        "presentation", "speed-mod"
    };
    assert(order == expected);

    order.clear();
    PlayLayerObjectRegistrationInput start;
    start.objectHandle = 202;
    start.objectId = 0x80f;
    start.classType = 0x14;
    start.maximumXCandidate = 180.0f;
    start.isSettingsObject = true;
    start.classType14SpecialCondition = false;
    start.specialArrayEnabled = true;
    start.specialArrayGuardA = true;
    start.specialArrayGuardB = true;
    start.specialArrayVirtualGate = false;
    start.mainColorMode = 1;
    assert(registerPlayLayerObject(start, state, callbacks));
    assert(state.allObjects.size() == 2);
    assert(state.maximumGameplayX == 250.0f);
    assert(state.specialObjects.size() == 1);
    assert(order[0] == "orientation");
    assert(order[2] == "unindexed");
    assert(order[3] == "groups");

    order.clear();
    PlayLayerObjectRegistrationInput startPosition;
    startPosition.objectHandle = 303;
    startPosition.objectId = 31;
    startPosition.classType = 0x1e;
    startPosition.maximumXCandidate = 300.0f;
    assert(registerPlayLayerObject(startPosition, state, callbacks));
    assert(state.startObjects == std::vector<std::uint64_t>{303});
    assert(state.counterObjects.size() == 1);
    assert(state.maximumGameplayX == 300.0f);

    assert(updatePlayLayerObjectSection(state, 101, {5, 9}));
    assert(sectionIndex.primary({4, 9}).empty());
    const std::vector<SectionObjectId> movedSectionObjects{101};
    assert(sectionIndex.primary({5, 9}) == movedSectionObjects);
    assert(removePlayLayerObjectFromSections(state, 101));
    assert(sectionIndex.primary({5, 9}).empty());
    assert(!removePlayLayerObjectFromSections(state, 101));

    PlayLayerObjectRegistrationInput counterStartConflict;
    counterStartConflict.objectHandle = 404;
    counterStartConflict.objectId = 0x64f;
    counterStartConflict.classType = 0x1e;
    counterStartConflict.maximumXCandidate = 275.0f;
    assert(registerPlayLayerObject(counterStartConflict, state, callbacks));
    assert(state.counterObjects.size() == 2);
    assert(state.startObjects == std::vector<std::uint64_t>{303});

    PlayLayerObjectRegistrationInput invalid;
    assert(!registerPlayLayerObject(invalid, state, callbacks));
    assert(state.allObjects.size() == 4);
}
