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



### Direct lifecycle callers recovered from targeted run #39 (Android64, 2026-12-29)

Artifact `18187429377`, generated from the verified `libcocos2dcpp.so` input. The following bodies and call references were exported from Ghidra; these are static binary findings, not runtime traces.

#### Confirmed caller ordering

- `PlayLayer::removeCheckpoint(bool)` — `0x006d2d38`: obtains either the first or last checkpoint wrapper, resolves its GameObject, calls `GJBaseGameLayer::removeObjectFromSection`, calls `GameObject::removeGlow`, performs an indirect virtual call through object vptr offset `+0x208`, then removes the checkpoint wrapper from its `CCArray` with release enabled. In the non-first branch it may additionally restore visibility/state on the new last checkpoint. The target of vptr+`0x208` is not yet identified; do not label it as destruction or deallocation.
- `LevelEditorLayer::removeObject(GameObject*, bool)` — `0x0076589c`: if undo recording is requested, clears the undo array and creates/adds an undo record first; then calls the object's virtual slot at vptr+`0x510` with argument `1`, calls `removeObjectFromSection`, calls `removeSpecial`, and sets an editor state flag. This body does not itself show a destructor call or direct release of the GameObject. The virtual slot target remains to be resolved for this specific dynamic type.
- `GJBaseGameLayer::addUIObject(GameObject*)` — `0x0097849c`: for objects not already marked at byte `+0x531`, records a position in a map, calls `removeObjectFromSection`, calls virtual vptr+`0x510` with `1`, adds the object to the UI-object CCArray at layer offset `+0x3548`, sets object section field `+0x274` to `-1`, marks byte `+0x531`, and may register a special effect bucket entry. This is a transfer out of normal section indexing into UI bookkeeping, not proof of object destruction.
- `GJBaseGameLayer::updateExtendedCollision(GameObject*, bool)` — `0x00961610`: only when object byte `+0x27c` changes, removes the old section membership, updates the flag, then dispatches through the layer vtable slot `+0x510` to add/update the object in the appropriate collision indexing.
- `LevelEditorLayer::removePlayerCollisionBlock()` — `0x00761284`: when its guard flag is set, clears that flag and calls `removeObjectFromSection` for each of two stored collision-block objects. No destruction is shown in this routine.
- `GJBaseGameLayer::reorderObjectSection(GameObject*)` — `0x00960d08`: calls `removeObjectFromSection` and then dispatches through layer vptr+`0x510` to reinsert/reclassify the object. This is explicitly a remove-then-add relocation operation.

#### Cross-reference confirmation

Ghidra reference sites to `removeObjectFromSection` include calls inside:
- `reorderObjectSection` at `0x00960d1c`
- `addUIObject` at `0x0097853c`
- `removePlayerCollisionBlock` at `0x007612b4` and `0x007612c8`
- `LevelEditorLayer::removeObject` at `0x007658d8`
- `PlayLayer::removeCheckpoint` at `0x006d2d78` and `0x006d2dc0`
- `updateExtendedCollision` at `0x00961638`
- `SetupObjectOptionsPopup::onDisableObject` at `0x00a74b6c`
- `LevelEditorLayer::handleAction` at `0x00772678` and `0x0077271c`

These call sites establish direct callers but not a universal deletion chain. In particular, `removeObjectFromSection` is shared by relocation, UI transfer, collision-index changes, checkpoint removal and editor operations.

#### Lifecycle interpretation boundary

Keep these operations distinct in Falkana until ownership and dynamic dispatch are resolved:
1. visual hiding / destroy animation (`GameObject::destroyObject` path),
2. section-bucket removal (`removeObjectFromSection`),
3. virtual slot `+0x510` reinsertion or other per-object operation,
4. UI/special/collision/checkpoint container bookkeeping,
5. reference-count release and destructor execution.

The current evidence does not prove that section removal frees a GameObject, nor does it establish the target of virtual slots `+0x208` and `+0x510` for every dynamic class. The `GameObject` destructor body shows retained-reference releases and buffer cleanup, but no recovered caller yet ties it to these routines' ordering.
