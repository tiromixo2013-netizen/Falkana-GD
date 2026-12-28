# PlayLayer lifecycle reconstruction — 2026-12-27

## Source evidence
Based on exported Geometry Dash 2.2081 ARM64 functions from targeted artifact 17940943198:
- PlayLayer::init — 0x006E5FD0
- PlayLayer::resetLevel — 0x006E5158
- PlayLayer::setupHasCompleted — 0x006DC284
- PlayLayer::createObjectsFromSetupFinished — 0x006D7CB0
- GJBaseGameLayer::sortSectionVector — 0x00995D80

## Recovered ordering
Initialization, incremental creation, finalization, and setup completion preserve the callback sequences represented in the lifecycle API.

### resetLevel tail (newly wired)
The recovered resetLevel body performs:
1. qsortAllChildrenWithIndex over the active layer child collections.
2. GJBaseGameLayer::sortSectionVector.
3. Continues the reset tail and startup-state handling.

The sortSectionVector helper sorts the per-section non-effect and collision-block buckets by unsigned GameObject unique ID (+0x384), repairing each GameObject secondary ordinal (+0x270). It does not merge the two global extended-collision vectors into section buckets. Falkana now mirrors this boundary with PlayLayerLifecycle::finishReset: sortSceneChildren callback, GameObjectSectionIndex::sortAllSecondarySections, then continueResetAfterSectionSort callback.

## Implementation
- include/falkana/gameplay/play_layer_lifecycle.hpp
- src/gameplay/play_layer_lifecycle.cpp
- tests/gameplay/play_layer_lifecycle_tests.cpp
- include/falkana/gameplay/game_object_section_index.hpp
- src/gameplay/game_object_section_index.cpp

The lifecycle coordinator remains engine-neutral. The Axmol adapter must bind scene-child ordering and the remainder of resetLevel. The index sort is now part of the explicit reset orchestration API; this does not claim the full resetLevel body or live game simulation is complete.

## Verification
Dedicated lifecycle and gameplay-core GitHub Actions must complete successfully before claiming CI pass. Android shared-library linking is not equivalent to runtime validation on M14/A05.
