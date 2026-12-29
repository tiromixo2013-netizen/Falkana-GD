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
    float maximumXCandidate{};
    bool isSettingsObject{};
    bool classType14SpecialCondition{};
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
    std::optional<SectionInsertion> sectionInsertion;
};

struct PlayLayerObjectRegistryState {
    // Monotonic per-PlayLayer identity source. Zero means exhausted.
    // Failed creations consume an ID rather than allowing stale handles to alias.
    std::uint64_t nextLogicalObjectHandle{1};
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
    std::function<void(std::uint64_t)> processSpecialPresentation;
    std::function<void(std::uint64_t)> updateSpeedModifier;
};

[[nodiscard]] bool removePlayLayerObject(
    PlayLayerObjectRegistryState& state, std::uint64_t logicalHandle) noexcept;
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
