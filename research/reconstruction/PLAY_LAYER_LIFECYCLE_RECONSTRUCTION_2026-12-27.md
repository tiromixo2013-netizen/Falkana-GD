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

### Virtual removal/deactivation targets recovered from targeted run #40 (Android64, 2026-12-29)

Artifact 18190183416, generated from the same verified libcocos2dcpp.so input. Ghidra exported the following function bodies:

- CCNode::removeMeAndCleanup() — 0x00bcaa54: its complete body dispatches through the node vptr at offset +0x200 with argument 1. The GameObject vtable identifies that slot as CCNode::removeFromParentAndCleanup(bool) (symbol-relative vtable offset +0x210, accounting for the Itanium address point at symbol+0x10). Thus the call from PlayLayer::removeCheckpoint through object vptr+0x208 resolves to removeMeAndCleanup, which in turn requests parent removal with cleanup enabled. This is scene-graph removal/cleanup dispatch; it is not itself proof that the GameObject allocation is freed.
- GameObject::deactivateObject(bool) — 0x007414e8: handles the deactivation flag at object byte +0x3d6; if already deactivated and called with false, it returns early. When its active/attached guard at +0x305 is set, it clears that guard, dispatches a virtual operation at vptr+0x148 with false, then calls removeFromParentAndCleanup(false) via vptr+0x200. It then clears/updates associated state and performs additional opacity/child-node handling. The function does not directly call the GameObject destructor or release the GameObject itself.
- The base GameObject vtable maps vptr+0x520 to GameObject::deactivateObject (0x007414e8). The CheckpointGameObject candidate vtable overrides that same slot with 0x00741ba8; therefore the LevelEditorLayer virtual call at vptr+0x510 from removeObject (symbol-relative slot +0x520) must be interpreted using the object's dynamic class. The checkpoint override body still needs its own targeted export before its semantics can be asserted.
- GameObject::removeGlow() — 0x00742b28: if the glow pointer at +0x2f0 is non-null, it releases that retained CCObject, dispatches a node virtual call at the same pointer's vptr+0x208, then clears the GameObject glow pointer. This is glow-component cleanup, not GameObject destruction.
- LevelEditorLayer::removeSpecial(GameObject*) — 0x0076547c: updates editor bookkeeping and removes the object from relevant special-trigger/effect/keyframe/audio-line arrays and group/sticky-group registries. Some branches call removeObject for a related object. Array removals use CCArray's release-enabled removal path. It does not establish that the passed GameObject itself is destructed.
- EditorUI::deleteObject(GameObject*, bool) — 0x007969f8: rejects null, copies one object flag, deselects the object, delegates to LevelEditorLayer::removeObject, then deactivates rotation/scale/transform controls. Despite its name, this wrapper does not directly invoke GameObject::~GameObject; its actual object-removal semantics flow through LevelEditorLayer::removeObject.

#### Refined checkpoint/editor lifecycle

The now-supported sequence for checkpoint removal is:
1. PlayLayer::removeCheckpoint removes the GameObject from section indexing.
2. It removes the glow component.
3. Its virtual call at object vptr+0x208 resolves to CCNode::removeMeAndCleanup.
4. removeMeAndCleanup delegates to removeFromParentAndCleanup(true).
5. The checkpoint wrapper is removed from its CCArray with release enabled.

For editor deletion, the supported chain is:
1. EditorUI::deleteObject deselects the GameObject.
2. LevelEditorLayer::removeObject optionally records undo, dispatches the dynamic-type virtual slot at vptr+0x510 (base GameObject slot is deactivateObject), removes section membership, and invokes removeSpecial.
3. The editor deactivation path removes the node from its parent without cleanup (removeFromParentAndCleanup(false)) when its active guard is set.
4. Editor transform controls are deactivated.

The two paths differ: checkpoint removal requests cleanup-enabled parent removal through removeMeAndCleanup; editor deactivation uses the deactivation method and cleanup-disabled parent removal. Neither path, from the recovered bodies alone, proves immediate GameObject deallocation. CCArray::removeObject(..., true) and CCObject::release can affect reference counts, but the final destructor point depends on ownership/refcount state and must be traced separately.

#### Remaining evidence gap

- Export and inspect CheckpointGameObject::deactivateObject at 0x00741ba8 and determine whether it delegates to the base implementation or changes behavior.
- Resolve the virtual call at GameObject vptr+0x148 used by deactivateObject before assigning it a semantic name.
- Trace the relevant retain/release ownership chain and destructor callers before implementing memory destruction in Falkana.
- The deleteObject name match is EditorUI::deleteObject; it is not a generic GameObject free/delete routine.

Static decompilation and vtable mapping only; no runtime behavior or immediate-free guarantee is claimed.
### Derived deactivation and visibility behavior from targeted run #41 (2026-12-29)

Artifact 18191306209 (966,426 bytes), run 52629812567, completed successfully. The three newly targeted bodies all decompiled to C.

- EnhancedGameObject::deactivateObject(bool), 0x00741ba8, is a wrapper around GameObject::deactivateObject(this, param_1). It snapshots byte +0x305 before the base call. Afterward it returns unless the object was previously active, is now inactive, and bytes +0x579 and +0x55a are both nonzero. Only then it dispatches a virtual call through vptr+0x728 with arguments (0, this, -1) and calls waitForAnimationTrigger(this). This is additional enhanced-object animation/trigger cleanup, not a direct destructor/free.
- CCNode::removeFromParentAndCleanup(bool), 0x00bcaa24, reads the parent pointer at node+0xd8. If non-null, it dispatches parent vptr+0x218 with (parent, this, cleanupFlag). The function itself delegates removal to the parent; the cleanup flag is forwarded unchanged. This body alone does not prove the child's allocation is freed.
- GameObject::setVisible(bool), 0x00741070, has a nontrivial state path. It may call the base CCSprite visibility method directly, or start/stop the particle system at +0x308, invoke GameObject virtual hooks at vptr+0x568/+0x570/+0x578, update the glow node at +0x2f0, and propagate visibility to the child node at +0x368. Thus setVisible(false) is not simply a sprite flag write; it also coordinates particles, glow, and child visuals.
- The EnhancedGameObject vtable confirms the common scene-graph slots: vptr+0x200 maps to removeFromParent; vptr+0x208 maps to removeFromParentAndCleanup; vptr+0x210 maps to removeMeAndCleanup. (The table file stores symbol-relative offsets, which are 0x10 larger than vptr-relative offsets.)
- The derived deactivateObject body calls the base implementation first. The additional virtual slot vptr+0x728 has not yet been resolved: the current vtable dump stops at symbol-relative offset 0x580, so it must not be assigned a guessed method name.

#### Updated interpretation

Editor deactivation on an EnhancedGameObject first executes the base GameObject deactivation (including its attached-state removal and state resets), then conditionally performs an additional virtual action and waits for an animation trigger. The base deactivation's visibility/scene-graph effects must be kept separate from object ownership and final destruction. GameObject::setVisible can stop/reset particles and synchronize glow/child visibility; removeFromParentAndCleanup only delegates to the parent with the supplied cleanup flag.

Next evidence needed: extend the vtable dump to include symbol-relative offset 0x738 (the derived virtual slot called at vptr+0x728), export waitForAnimationTrigger, resolve the parent's removeChild implementation/cleanup semantics, and trace retain/release paths and destructor callers. No immediate-free guarantee is established.

### Resolved enhanced deactivation dispatch from targeted run #42 (Android64, 2026-12-30)

Artifact `18214982913` from workflow run `52689138588` completed successfully. The extended `EnhancedGameObject` vtable dump now reaches the previously missing slot:

- The deactivation body calls through object `vptr+0x728`.
- With the Itanium vtable address point at symbol+0x10, this is symbol-relative offset `0x738`.
- `_ZTV18EnhancedGameObject` at `0x01253c70` maps symbol-relative `+0x738` to `updateSyncedAnimation` at `0x00ab0ccc`.
- Therefore the previously unresolved virtual dispatch is now identified as `EnhancedGameObject::updateSyncedAnimation`; it is not `updateAnimateOnTrigger` (the adjacent symbol-relative slot `+0x740`, target `0x00abece8`).

The same run exported `EnhancedGameObject::waitForAnimationTrigger` at `0x00ab0c8c` (64 bytes). Its body:
1. clears byte `+0x581`,
2. sets byte `+0x306`,
3. zeros four 32-bit fields at `+0x544`, `+0x540`, `+0x53c`, and `+0x538`,
4. calls the virtual function at object `vptr+0x380` with argument `0`.

The caller xrefs include `EnhancedGameObject::deactivateObject` at `0x00741c0c`, confirming this helper is part of the enhanced deactivation path. Its indirect target at `vptr+0x380` is not yet semantically identified here.

#### Parent removal dispatch clarification

`CCNode::removeFromParentAndCleanup(bool)` at `0x00bcaa24` reads the parent pointer at child offset `+0xd8` and dispatches through the **parent** vtable at `parent vptr+0x218`, forwarding `(child, cleanupFlag)`. In the EnhancedGameObject vtable candidate, symbol-relative `+0x228` (address-point-relative `+0x218`) resolves to `0x00c16784`, a `removeChild` overload. This is the relevant parent-side target to inspect; the adjacent `0x00bcaa74` slot is symbol-relative `+0x220` and must not be substituted for the `+0x218` dispatch.

The run #42 artifact does not yet contain a decompilation of `updateSyncedAnimation` or the parent-side `removeChild` target, so their internal behavior remains open. It also does not establish the final retain/release count or the exact point at which a removed GameObject allocation is destroyed.

#### Next targeted recovery

The follow-up Ghidra pass explicitly exports:
- `updateSyncedAnimation` at `0x00ab0ccc`,
- the parent `removeChild` dispatch target at `0x00c16784`,
- adjacent base `removeChild` routine at `0x00bcaa74`.

This is static binary reconstruction only; runtime ownership and deallocation remain unverified.
