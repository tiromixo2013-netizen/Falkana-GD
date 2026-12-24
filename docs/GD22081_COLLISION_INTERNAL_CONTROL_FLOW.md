# Geometry Dash 2.2081 — native collision routine recovery

## Evidence identity

This recovery is against the Library-recovered Android ARM64 ELF:

- File: `libcocos2dcpp.so`
- SHA-256: `0926fc6ea6802128f057008b7840708c46765acb8df57d1968c966e41d72089d`
- Build ID: `ca621323d54c1d94f5f13a2778ce9c8baa31b9a8`
- Function: `PlayerObject::collidedWithObjectInternal(float, GameObject*, cocos2d::CCRect, bool)`
- ELF VA: `0x0062ea78`
- Size: `6768 bytes (0x1a70)`

The full native body was disassembled with LLVM objdump over `0x0062ea78..0x006304e8`. The first-pass extraction contains 126 direct BL instructions targeting 37 unique addresses, plus 32 vtable-slot loads. These are static callsites, not counts of runtime executions.

## Newly resolved vtable slot: GameObject +0x6F8

The two indirect callsites are:

| Callsite | Native operation immediately after dispatch |
|---|---|
| `0x0062eed4` | compares returned `w0` with `0x15` |
| `0x0062fba0` | compares returned `w0` with `0x15` |

The receiver at both sites is the `GameObject*` held in `x22`. The vtable load is `ldr x1, [x1, #0x6f8]`, followed by `blr x1`.

This slot is now resolved from the original `GameObject` vtable relocation, not inferred from the comparison:

- `GameObject` vtable symbol: `0x011534a0`
- Itanium vtable address point: symbol + `0x10`
- Slot byte offset: `0x6f8`
- ELF relocation at the corresponding vtable entry: `R_AARCH64_RELATIVE`, addend `0x00620894`
- ELF symbol at `0x00620894`: `GameObject::getType() const` (8-byte function)
- The getter body is `ldr w0, [x0, #0x388]; ret`; it reads the stored object type from `GameObject +0x388`.

Therefore `GameObjectVSlot::GetType = 0x6f8` is supported by both the callsite shape and the original vtable relocation. The returned value is the 32-bit object type stored at `GameObject +0x388` and is compared against `0x15` at both collision sites. This resolves the earlier "unknown slot" note in `GD22081_PLAYER_UPDATE_DISASSEMBLY.md`; it does not resolve every other indirect dispatch in the function.

## Direct native call inventory

The 126 direct calls collapse to these 37 targets. Repeated calls are listed with their number of static callsites.

| Native target | Callsites | Role evidenced by call graph |
|---|---:|---|
| `CCRect::equals(CCRect const&)` | 1 | Empty/supplied rectangle branch |
| `CCRect::intersectsRect(CCRect const&)` | 7 | Rectangle intersection gates |
| `CCRect::getMinX()` | 2 | Rectangle edge calculations |
| `CCRect::getMaxX()` | 3 | Rectangle edge calculations |
| `CCRect::getMinY()` | 1 | Rectangle edge calculations |
| `CCRect::getMaxY()` | 2 | Rectangle edge calculations |
| `CCRect` copy constructor | 4 | Local rectangle snapshots |
| `CCRect(float,float,float,float)` | 2 | Constructed collision rectangles |
| `CCPoint` copy constructor | 4 | Position snapshots |
| `CCPoint(float,float)` | 7 | Position/response points |
| `PlayerObject::flipMod()` | 7 | Gravity/orientation sign |
| `PlayerObject::isFlying()` | 7 | Flight-mode response branches |
| `PlayerObject::isInNormalMode()` | 1 | Mode-specific collision branch |
| `PlayerObject::isSafeSpiderFlip(float)` | 1 | Spider/safe-flip path |
| `PlayerObject::isSafeFlip(float)` | 1 | Safe-flip path |
| `PlayerObject::hitGround(GameObject*,bool)` | 4 | Ground response |
| `PlayerObject::hitGroundNoJump(GameObject*,bool)` | 4 | Ground response without jump |
| `PlayerObject::updateCollideBottom(float,GameObject*)` | 4 | Bottom-side response |
| `PlayerObject::updateCollideTop(float,GameObject*)` | 4 | Top-side response |
| `PlayerObject::updateCollideLeft(float,GameObject*)` | 1 | Left-side response |
| `PlayerObject::updateCollideRight(float,GameObject*)` | 1 | Right-side response |
| `PlayerObject::updateLastGroundObject(GameObject*)` | 3 | Ground-object state |
| `PlayerObject::setYVelocity(double,int)` | 8 | Vertical velocity response |
| `PlayerObject::didHitHead()` | 3 | Head-hit state |
| `PlayerObject::stopDashing()` | 2 | Dash termination |
| `PlayerObject::checkSnapJumpToObject(GameObject*)` | 2 | Snap-jump handling |
| `PlayerObject::exitPlatformerAnimateJump()` | 2 | Platformer jump exit |
| `PlayerObject::gameEventTriggered(int,int)` | 2 | Gameplay event forwarding |
| `GameObject::getLastPosition()` | 2 | Moving-object history |
| `GameObject::getScalePosDelta()` | 3 | Object movement/scale delta |
| `GameObject::slopeYPos(CCRect)` | 1 | Slope geometry |
| `GameObject::slopeFloorTop()` | 1 | Slope geometry |
| `GameObject::destroyObject()` | 4 | Object destruction |
| `GJBaseGameLayer::destroyObject(GameObject*)` | 4 | Layer-mediated destruction |
| `GameManager::sharedState()` | 1 | Global game-state lookup |
| `_Unwind_Resume` | 1 | Exception cleanup |
| `0x004d9150` | 1 | Unresolved tail target; do not assign a guessed name |

The call inventory is generated from the native function body. The semantic role column is intentionally limited to what the target names and surrounding instructions support; it is not a substitute for full branch reconstruction.

## Indirect dispatch inventory

| Vtable byte offset | Static loads | Current interpretation |
|---|---:|---|
| `0x0c0` | 18 | Original CCNode position getter path |
| `0x520` | 5 | `GameObject::getObjectRect()` |
| `0x528` | 5 | `GameObject::getObjectRect(float,float)` |
| `0x540` | 2 | `GameObject::getRealPosition()` |
| `0x6f8` | 2 | `GameObject::getType() const`, now confirmed by vtable relocation |

The `0x0c0` loads occur on the player receiver in the examined paths. The `0x520`, `0x528`, `0x540`, and `0x6f8` accesses use the player or GameObject receiver according to the individual site; do not globally treat every slot as a GameObject-only method. The exact callsite receiver and register setup must be preserved when implementing dispatch.

## Control-flow regions recovered

- **Entry and flags (`0x62ea78–0x62eb18`):** stores `dt` and object pointer, reads player flags `+0xad0/+0xad1`, conditionally derives complementary states from `+0xad2`, then compares the supplied rectangle with the native empty rectangle.
- **Implicit rectangle acquisition (`0x62eb20–0x62eb6c`):** for an empty supplied rectangle, obtains the player's rectangle, rejects a null object, then obtains the object's rectangle through original virtual dispatch.
- **Margin and moving-object path (`0x62eb6c–0x62ecdc`):** reads `+0xb40`, `+0x989`, `+0xac0`; selects margin 10 or 15 and the flying fallback 6, multiplied by `flipMod()`; reads object byte `+0x4fd`; compares last/current object positions and player position, including sideways and gravity-flipped paths.
- **Geometry and slope gates (`0x62ed00–0x62f420`):** constructs/queries rectangles, tests intersections, and invokes slope helpers. Branches may reject, continue into side-response paths, or route through layer-mediated object destruction.
- **Player response paths (`0x62f420–0x6303d0`):** multiple bottom/top/left/right and ground/head branches update player state and velocity; some branches call snap-jump, safe-flip, dash-stop, platformer exit, and game-event routines.
- **Final cleanup/return (`0x6303d0–0x6304e8`):** includes game-manager state lookup, final rectangle/flying checks, object destruction, exception cleanup and return.

The ranges are coarse navigation regions, not a complete pseudocode translation. In particular, the same response helper can be reached from multiple geometry branches with different state and arguments.

## Implementation consequences

1. The `0x6f8` method can now be named safely in the ABI contract; the previous unresolved-slot warning should be removed.
2. The function is not an AABB-only test. A correct port must preserve moving-object history, mode/orientation gates, slope geometry, player response, events, and object destruction.
3. The original PlayerObject/GameObject receiver layouts and vtables must remain separate from Axmol shadow/presentation nodes.
4. Do not call original ELF addresses or link the original Cocos/GLES implementation into the Vulkan-only runtime. Reconstruct source-level behavior and route the original-object operations through verified compatibility wrappers.
5. No gameplay code was ported, compiled, or executed by this recovery step. It improves the evidence map only; it does not make collision gameplay complete or the game playable.

## Follow-up correction

In `GD22081_PLAYER_UPDATE_DISASSEMBLY.md`, the `0x6f8` entry is no longer unresolved: it is `GameObject::getType() const`. The remaining unverified dispatches and unresolved tail target must stay explicitly marked as such.
