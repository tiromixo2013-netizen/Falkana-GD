# PlayerObject::update and collision wrapper — ARM64 recovery notes

## Exact recovered input

This analysis is against the Library-recovered file:

- `libcocos2dcpp.so`
- SHA-256: `0926fc6ea6802128f057008b7840708c46765acb8df57d1968c966e41d72089d`
- ELF Build ID: `ca621323d54c1d94f5f13a2778ce9c8baa31b9a8`
- AArch64 ELF64, file size 19,077,352 bytes.

An older branch analysis document records a different SHA-256 for a same-sized extraction. Treat that older hash as a separate artifact until the files are compared; do not silently merge their evidence. The Build ID matches the currently recovered file.

## 1. PlayerObject::collidedWithObject(float, GameObject*, CCRect, bool)

Native symbol:
- ELF VA: `0x006387c4`
- Size: 188 bytes (`0xbc`)
- Mangled name: `_ZN12PlayerObject18collidedWithObjectEfP10GameObjectN7cocos2d6CCRectEb`

Verified ARM64 behavior:
1. Reads the original PlayerObject byte at `this + 0x99b` as the sideways-player flag.
2. Copies the by-value `CCRect` argument to a local stack object using the original Cocos `CCRect` copy constructor.
3. If `this[0x99b] == 0`, calls `PlayerObject::collidedWithObjectInternal(dt, object, copiedRect, skipPre)` at `0x0062ea78`.
4. Otherwise calls `PlayerObject::handleRotatedObjectCollision(dt, object, copiedRect, skipPre)` at `0x00638738`.
5. Returns the selected callee's boolean result.
6. Checks the stack canary before returning.

The community decompilation currently implements the four-argument overload as `return false;`. This is a confirmed missing source body, not a missing native implementation.

**ABI correction:** the native mangled symbol takes `cocos2d::CCRect` by value. The community header declares this overload with `cocos2d::CCRect&`. That declaration does not match the Android ARM64 native ABI. A source restoration must correct the declaration/definition consistently and audit all call sites; do not silently preserve the reference signature and claim ABI parity.

Related native routines:
- `handleRotatedObjectCollision(float, GameObject*, CCRect, bool)`: `0x00638738`, 140 bytes.
- `handleRotatedCollisionInternal(float, GameObject*, CCRect, bool, bool, bool)`: `0x006385c0`.
- `collidedWithObjectInternal(float, GameObject*, CCRect, bool)`: `0x0062ea78`, 6768 bytes.

The rotated helper copies the rectangle and forwards to `handleRotatedCollisionInternal` with its final two boolean flags set to false. The internal routine obtains the player's current position through the original CCNode vtable slot at byte offset `0xc0`, copies that CCPoint, calls `rotateGameplayObject(object)` and `rotatePreSlopeObjects()`, then routes through `collidedWithObjectInternal` or `collidedWithSlopeInternal` according to its slope-path flag. It obtains the post-collision position through the same getter, computes the inverse-rotated position as `(oldX + (newY - oldY), oldY - (newX - oldX))`, writes it through the original CCNode vtable slot at byte offset `0xb8`, then calls `unrotateGameplayObject(object)` and `unrotatePreSlopeObjects()`. The slope path returns false; otherwise it returns the underlying object-collision result. These offsets are verified for this native build only, not Axmol. This exact body is still not a substitute for the deeper collision routine.

## 2. PlayerObject::update(float)

Native symbol:
- ELF VA: `0x0063f4d8`
- Size: 3324 bytes (`0xcfc`)
- Mangled name: `_ZN12PlayerObject6updateEf`

The native body is present in the recovered ELF, while the public community `PlayerObject.cpp` has no matching definition.

Verified initial control flow:
- Reads the double at `this + 0x7e8` and compares it with zero.
- In the non-negative path, reads current height at `this + 0xa70`, float state at `this + 0x7f4`, and another float at `this + 0x7f0`. It computes a bounded interpolation ratio and updates primary/secondary player colors through `GameToolbox::multipliedColorValue` and `PlayerObject::setSecondColor`.
- Reads Y velocity at `this + 0x978` and clamps it against constants loaded from the function's literal pool. If additional player flags are set, it also clamps the value at `this + 0xac8`.
- Several early-return paths check the byte at `this + 0x998`; the function uses a stack canary.
- The later body calls the original movement/state helpers `updateStateVariables` (`0x00632174`), `updateJumpVariables` (`0x0062e528`), `updateJump` (`0x00634c40`), `updateMove` (`0x0062b290`), and other player helpers.
- It also invokes original Cocos actions, particle-system methods, director/window-size access, texture-cache access and virtual methods. These are concrete compatibility dependencies, not optional rendering decoration.

Confirmed direct call targets found in this function include:
- Player routines: `updateStateVariables`, `updateJumpVariables`, `updateJump`, `updateMove`, `stopDashing`, `updateDashAnimation`, `levelFlipping`, `runNormalRotation`, `setSecondColor`, `flipMod`, `isFlying`, `getCurrentXVelocity`, `setYVelocity`, `addToYVelocity`.
- GameObject: `getLastPosition`.
- GameToolbox: `multipliedColorValue`.
- Cocos services: `CCNode::runAction`, `CCNode::getActionByTag`, `CCNode::stopAllActions`, `CCSequence::create`, `CCDelayTime::create`, `CCCallFunc::create`, particle `stopSystem/resumeSystem`, `CCDirector::sharedDirector/getWinSize`, and `CCTextureCache::sharedTextureCache/addImage`.
- Indirect calls through original vtables also occur; these require receiver-specific ABI verification.

## 3. Integration decision

Do not copy the ARM64 function bytes into Falkana, and do not invoke these addresses in the Vulkan-only runtime. The original ELF contains its Cocos implementation and a GLES dependency. The useful path is source restoration from the disassembly, with each Cocos operation redirected through the existing original-object compatibility boundary.

For `collidedWithObject`, the top-level dispatch is small enough to restore as source once the by-value ABI declaration and helper declarations are reconciled.

For `PlayerObject::update`, the full 3324-byte body is not yet a source port. Its Cocos action/particle/texture/window calls and indirect virtual dispatch must be mapped before an implementation can be considered safe. Do not replace it with a simplified update loop or a synthetic physics step.

## Status

This document records verified disassembly and source gaps. No claim is made that either function has yet been restored in the imported source tree, compiled into Falkana, or run in the Axmol Vulkan runtime.


## 4. collidedWithObjectInternal — verified native gates and call graph

Native body:
- ELF VA: `0x0062ea78`
- Size: 6768 bytes (`0x1a70`)
- AArch64 ABI: `(PlayerObject*, float, GameObject*, cocos2d::CCRect by value, bool)`.

The first section of the body has these confirmed operations:

1. Reads player flags at `+0xad0`, `+0xad1`, and `+0xad2`; the third flag selects complementary boolean state when the first two flags are both enabled.
2. Compares the supplied rectangle with the native empty rectangle using `CCRect::equals`. The empty-rectangle path obtains both player and object rectangles through their original vtables (GameObject/CCNode receiver calls); null object is rejected on this path.
3. Reads `PlayerObject +0xb40` and `+0x989` to choose a collision margin path. The margin begins at 10.0 and changes to 15.0 when the signed integer at `+0xac0` is positive. It is multiplied by `flipMod()`; in the flying/non-`+0xb40` branch the margin is instead 6.0 times `flipMod()`.
4. Reads the object's byte at `+0x4fd` and the player's sideways flag at `+0x99b`. It obtains the object's last position and current real position, and compares the object's movement against the player's current position and gravity-flipped state (`+0x997`). This is a swept/moving-object path, not merely a static AABB test.
5. The later body includes branches to the native rectangle intersection helpers, slope helpers, object destruction, player collision-side handlers, ground/head response, snap-jump logic, and game-event forwarding.

Verified direct native call targets in this 6768-byte function (names from the ELF symbol table):

- Geometry: `CCRect::equals`, `CCRect::intersectsRect`, `getMinX/getMaxX/getMinY/getMaxY`, `CCPoint` constructors.
- Object state/shape: `GameObject::getLastPosition`, `GameObject::getScalePosDelta`, `GameObject::slopeFloorTop`, `GameObject::slopeYPos(CCRect)`, `GameObject::destroyObject`.
- Player response: `flipMod`, `isFlying`, `isInNormalMode`, `isSafeFlip`, `isSafeSpiderFlip`, `checkSnapJumpToObject`, `updateLastGroundObject`, `updateCollideBottom/Top/Left/Right`, `setYVelocity`, `exitPlatformerAnimateJump`, `hitGround`, `hitGroundNoJump`, `didHitHead`, `stopDashing`, `gameEventTriggered`.
- Layer/manager: `GJBaseGameLayer::destroyObject`, `GameManager::sharedState`.

This is evidence that the native collision function owns more than overlap detection: it performs player response, slope handling, velocity changes, ground/head state transitions, event dispatch, and object destruction. A replacement that only filters candidates through the spatial index cannot be called a gameplay collision implementation.

**ABI boundary implication:** this function makes original virtual calls on both PlayerObject and GameObject, including rectangle/position access. Those receiver objects and their vtables must remain original-layout objects. The compatibility layer must provide the required Cocos value types and operations without substituting Axmol node pointers.

**Not yet ported:** the complete branch-by-branch response logic and every virtual callsite have not yet been reconstructed as C++ source. The observations above are a verified first-pass map, not a completed collision port.


### Verified indirect dispatch inventory

The native collision routine contains repeated original-object virtual dispatch. The first-pass disassembly counts these load sites (not unique methods):

- Receiver vtable byte offset `0x520`: 5 loads, matching the previously identified `GameObject::getObjectRect()`.
- Receiver vtable byte offset `0x528`: 5 loads, matching `GameObject::getObjectRect(float,float)`.
- Receiver vtable byte offset `0x540`: 2 loads, matching `GameObject::getRealPosition()`.
- Receiver vtable byte offset `0xb8`: 4 loads, and `0xc0`: 27 loads across the observed player/object paths. These are CCNode position setter/getter dispatches in the original ABI; they are not Axmol vtable slots.
- Receiver vtable byte offset `0x6f8`: 2 loads in `collidedWithObjectInternal`. Both callsites dispatch on the `GameObject*` receiver and compare the returned value with `0x15`. The original `GameObject` vtable relocation at slot `0x6f8` resolves to `GameObject::getType() const` (`0x00620894`), so this slot is now confirmed. See `GD22081_COLLISION_INTERNAL_CONTROL_FLOW.md` for the relocation and callsite evidence.
- Additional indirect dispatches include a call through a vtable pointer at byte offset `0x500` on a layer/object path and other non-vtable indirections. Their receiver identity and signatures require local callsite inspection.

The inventory reinforces a practical next integration task: implement/test the exact CCNode position and GameObject rectangle/real-position calls at the original-object boundary first, then resolve the remaining unknown slots. Do not infer the meaning of `0x6f8` from its frequency or substitute an Axmol method with a superficially similar name.
