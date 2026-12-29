#pragma once

#include "falkana/gameplay/logical_game_object_state.hpp"

#include <cstdint>
#include <functional>
#include <optional>
#include <vector>
#include "falkana/gameplay/game_object_section_index.hpp"

namespace falkana::gameplay {

// Engine-neutral input distilled from the Android64 PlayLayer::addObject body.
// Opaque handles identify gameplay objects; they are not Cocos/Axmol pointers.
struct PlayLayerObjectRegistrationInput {
    std::uint64_t objectHandle{};
    int objectId{};
    int classType{}; // GameObject virtual type query at vtable offset 0x6f8.
    float maximumXCandidate{}; // X component returned by the original object query.
    bool isSettingsObject{};

    // The original class-type-0x14 branch uses three independent object facts.
    bool classType14SpecialCondition{};

    // The original +0x4d4/+0x4d0/+0x5b0/+0x5b1/+vtable-0x688 gate.
    bool specialArrayEnabled{};
    bool specialArrayGuardA{};
    bool specialArrayGuardB{};
    bool specialArrayVirtualGate{};

    bool hasSecondaryColor{};
    int mainColorMode{};
    int secondaryColorMode{};
    bool clearObjectFlagForRunMode{};

    bool isSpeedObject{};
    bool speedRegistrationFlag{};

    // Supplied only after the caller applies the recovered binary section-coordinate calculation.
    std::optional<SectionInsertion> sectionInsertion;
};

struct PlayLayerObjectRegistryState {
    // Authoritative engine-neutral object records; visual nodes are adapters only.
    std::vector<LogicalGameObjectState> logicalObjects;
    std::vector<std::uint64_t> allObjects;
    std::vector<std::uint64_t> startObjects;
    std::vector<std::uint64_t> counterObjects;
    std::vector<std::uint64_t> specialObjects;
    std::vector<std::uint64_t> speedObjects;
    std::optional<float> maximumGameplayX;
    GameObjectSectionIndex* sectionIndex{};
};

struct PlayLayerObjectRegistrationCallbacks {
    std::function<void(std::uint64_t)> determineSlopeDirection;
    std::function<void(std::uint64_t)> updateOrientation;
    std::function<void(std::uint64_t)> refreshObjectState;
    std::function<void(std::uint64_t)> registerObjectInLookup;
    std::function<void(std::uint64_t)> markObjectUnindexed;
    std::function<void(std::uint64_t)> addToGroups;
    std::function<void(std::uint64_t)> addObjectCounter;
    std::function<void(std::uint64_t, int, bool)> resolveActiveColor;
    std::function<void(std::uint64_t)> clearRunModeObjectFlag;
    // Owns engine-facing special visuals/portal helpers; may register derived objects.
    std::function<void(std::uint64_t)> processSpecialPresentation;
    std::function<void(std::uint64_t)> updateSpeedModifier;
};

// Mirrors the stable logical bookkeeping order in PlayLayer::addObject.
// Scene attachment, generated portal sprites and Axmol node ordering are deliberately
// delegated to processSpecialPresentation and the Axmol adapter, not stored in this registry.
// Lifecycle hooks mirror addToSection/removeObjectFromSection/updateObjectSection.
// update requires an already-computed coordinate; this layer never guesses the binary formula.
[[nodiscard]] bool removePlayLayerObjectFromSections(
    PlayLayerObjectRegistryState& state, SectionObjectId objectId) noexcept;
[[nodiscard]] bool updatePlayLayerObjectSection(
    PlayLayerObjectRegistryState& state, SectionObjectId objectId,
    SectionCoordinate computedSection);

[[nodiscard]] bool registerPlayLayerObject(
    const PlayLayerObjectRegistrationInput& input,
    PlayLayerObjectRegistryState& state,
    const PlayLayerObjectRegistrationCallbacks& callbacks);

} // namespace falkana::gameplay
