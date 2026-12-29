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


## GameObject destruction / opacity dispatch (Android64, 2026-12-29)

### Evidence
Targeted Ghidra recovery run #37 (artifact `18186602592`, source library `libcocos2dcpp.so`):
- `GameObject::destroyObject` — VA `0x007448f4`
- `GameObject::setOpacity` — VA `0x0074453c`
- non-virtual `GameObject::setOpacity` thunk — VA `0x00744780`
- `GameObject::~GameObject` — VA `0x00741cd8`
- `GJBaseGameLayer::destroyObject` — VA `0x0098b248`
- `GJBaseGameLayer::removeObjectFromSection` — VA `0x00960b54`

### ABI-correct virtual slot interpretation
The recovered `_ZTV10GameObject` candidate begins at `0x012534a0`; its address point used by the object is `vtable + 0x10`. In the symbol-relative dump:
- `vtable + 0x380` is `getOpacity` (`0x00bcacec`).
- `vtable + 0x390` is `GameObject::setOpacity` (`0x0074453c`).
Consequently, the call at `vptr + 0x380` in `GameObject::destroyObject` resolves to symbol-relative `vtable + 0x390`, i.e. `setOpacity(0)`. This resolves the earlier apparent get/set ambiguity; do not interpret the call offset against the vtable symbol start.

### Recovered destroy sequence (only what is proven)
`GameObject::destroyObject` sets byte flags at object offsets `+0x3ba` and `+0x306`, then virtually dispatches `setOpacity(0)`. `GameObject::setOpacity` stores the requested opacity at `+0x520`, applies the `+0x434` multiplier and `+0x306` destroyed/hidden gate, then propagates opacity to the sprite, glow, attached child objects and related visual components. The `+0x306` flag therefore suppresses the base visual opacity during destruction. This is a visual transition, not proof of deallocation or section removal.

### Derived opacity overrides recovered
- `PlayerObject::setOpacity` — `0x00720ca0`, calls base and propagates opacity to its attached visual nodes.
- `AnimatedGameObject::setOpacity` — `0x0084af98`, propagates to animation/particle children.
- `EffectGameObject::setOpacity` — `0x0084b06c`, updates its associated effect controller.
- `KeyframeGameObject::setOpacity` — `0x0084b0ac`, includes its half-opacity state and child propagation.
- `LabelGameObject::setOpacity` — `0x0084b154`, updates its associated label component.
Several derived vtables override the same virtual slot; the recovered candidate dumps agree on the symbol-relative `+0x390) slot.

### Lifecycle boundary still unresolved
`GJBaseGameLayer::destroyObject` runs pickup effects where applicable, calls `playDestroyObjectAnim`, then `GameObject::destroyObject`, and finally handles the type-0x15 game event. The recovered body does not directly call `removeObjectFromSection`. That helper separately removes section-indexed entries and updates section bookkeeping. Do not connect `removePlayLayerObject` or Axmol visual cleanup to this path until callers, ownership, and ordering are recovered. `GameObject::~GameObject` releases several retained references and arrays, but its destructor is not evidence of when the game invokes it.

### Verification status
This section records static ARM64 decompilation and vtable evidence only. It does not claim live runtime integration, object deallocation timing, or a complete destroy pipeline.


### Section movement/removal evidence from run #37
- `GJBaseGameLayer::updateObjectSection` (`0x009614c8`) returns immediately when GameObject section field `+0x274` is negative. Otherwise it derives section coordinates from object doubles `+0x3a0/+0x3a8` and layer scales `+0x3688/+0x368c`; when the derived section differs from `+0x274/+0x278`, it calls `reorderObjectSection`. A conditional out-of-range path also inserts the object into a dictionary at layer `+0x1078` and sets object byte `+0x3d6`.
- `GJBaseGameLayer::removeObjectFromSection` (`0x00960b54`) is a separate bookkeeping operation. It uses section coordinates `+0x274/+0x278`, secondary ordinal `+0x26c), and performs swap-with-last removal while repairing the moved object's ordinal. It has distinct branches for `+0x3f4 == 0x718`, `+0x27c`, and `+0x388 == 7`; therefore it is not a generic single-vector erase.
- The recovered `GJBaseGameLayer::destroyObject` body does not directly invoke `removeObjectFromSection`. Keep visual opacity, section bookkeeping, dictionary membership, logical registry removal, and destructor/refcount release as separate lifecycle stages until a caller chain proves their ordering.
