# Player movement reconstruction batch 01 — GD 2.2081 ARM64

Date: 2026-12-26  
Target: `toolchain/reverse-engineering-lab`  
Binary: Android ARM64 `libcocos2dcpp.so`, Geometry Dash 2.2081  
Evidence: preserved Ghidra instruction exports under `Ghidra-Decompilation/libcocos2dcpp/disassembly/`.

## Scope

This batch covers six coupled PlayerObject routines, not just one function:

| Routine | Android VA | Body bytes | Export |
|---|---:|---:|---|
| `updateJump(float)` | `0x00734C40` | 4,224 | `0x734c40_updateJump.asm.txt` |
| `updateMove(float)` | `0x0072B290` | 5,224 | `0x72b290_updateMove.asm.txt` |
| `flipGravity(bool,bool)` | `0x0072E7D8` | 520 | `0x72e7d8_flipGravity.asm.txt` |
| `ringJump(RingObject*,bool)` | `0x0073BC08` | 2,924 | `0x73bc08_ringJump.asm.txt` |
| `spiderTestJumpY(bool)` | `0x00735D68` | 2,756 | `0x735d68_spiderTestJumpY.asm.txt` |
| `spiderTestJumpX(bool)` | `0x00736864` | 2,756 | `0x736864_spiderTestJumpX.asm.txt` |

These are the correct Android virtual addresses. In particular, `updateJump` is **0x00734C40** and `updateMove` is **0x0072B290**.

## Findings: updateJump

The routine is a large state machine with 1,058 instruction lines, many conditional branches (127 `cbz/cbnz` and 53 conditional `b.*` branches), and 25 distinct direct call targets.

Observed entry/setup:
- Saves the float delta from `s0`, retains `this` in `x19`, reads mode/state bytes at `+0xAD0`, `+0xAD1`, `+0xAD2`, and early-outs through the branch at `0x00734CA8` when the combined state gate is active.
- Reads and writes several jump-related counters/state bytes around `+0x95D` through `+0x966`; also updates integer values at `+0x968`, `+0x96C`, and `+0x970`.
- Reads timing/velocity values at `+0x978`, `+0x9C8`, `+0x9E8`, `+0xA70`, and `+0xAC8`; these are observed accesses, not semantic member names.
- Has distinct branches gated by bytes at `+0x993`, `+0x997`, `+0x995`, `+0x996`, `+0x999`, `+0x9BC`, `+0x9E4`, `+0x9F4`, `+0xB29), `+0xB2B`, and `+0xB40`.
- Calls gravity inversion at `0x0072E7D8) from a branch near `0x00735B7C`; this confirms that gravity changes are part of jump-state behavior, but does not identify the meanings of the gating flags.

Most frequent direct callees:
- `0x00722AD0` (14 calls)
- `0x00723F90` (11)
- `0x00723F78` (11)
- `0x00722B10` (8)
- `0x00725304` (7)
- `0x00E153B8` (5)
- `0x00671608` (5)

The call list contains velocity/state helpers, game-layer/event or Cocos-facing calls, and container/runtime helpers. Their prototypes and effects must be resolved before translating the control flow. In particular, do not assume that every call to `0x00723F78` is the same semantic event without checking its arguments and callers.

## Findings: updateMove

The routine is 1,308 instruction lines, with 153 `cbz/cbnz` branches and 89 conditional `b.*` branches. It is not a simple velocity integration function.

Observed entry/setup:
- Reads `float` at `this+0x9CC`, `double` at `this+0x798`, and computes a scaled value using the incoming delta.
- Early branch decisions use `+0x988`, `+0x67C`, `+0xAF8`, `+0xAD0), `+0xAD1`, and `+0xAD2`.
- The main paths repeatedly use `+0xAC8`, `+0xB28`, `+0xB29`, `+0xB2A`, `+0xB2B`, `+0xAE0), `+0xAE4`, `+0xAE8), `+0xAF0), `+0xAF8), `+0x9B8), `+0x9E4), and `+0x9F0`.
- There are paths that update `+0xAC8`, `+0x9B8`, `+0xAE0), `+0xAE4), `+0xAE8), `+0xB28), `+0xB2B), `+0xB64), and `+0xB98). This is evidence of stateful movement modifiers, not proof of the exact field meanings.
- A long branch beginning around `0x0072B4B4` uses temporary C++ container/string-like objects, capacity/size checks, and cleanup paths. The repeated atomic reference-count decrements and destructor calls are consistent with compiler-generated lifetime management; they are not evidence of per-frame heap allocation by themselves.
- Tail blocks around `0x0072C654` update a float at `+0x9B8` using a bounded delta calculation. The exact meaning of that field is still unresolved.

Most frequent direct callees:
- `0x00E18BA4` (11 calls)
- `0x00E153B8` (8)
- `0x00E18D28` (5)
- `0x005D9B10` (4)
- `0x006712E0` (3)
- `0x00671608` (2)
- `0x00726638` (2)
- `0x005D8860` (2)
- `0x0072A2C4` (2)
- `0x00722D14` (2)

This function has a substantial runtime/container-helper footprint in addition to floating-point movement math. Before optimizing it, resolve which temporary objects are local RAII wrappers and which paths actually allocate or mutate persistent movement state.

## Supporting routines in the same batch

### flipGravity — 0x0072E7D8
A compact 520-byte routine. It compares the requested gravity flag with the current byte at `+0x997`, calls helper `0x0072A060`, updates that byte, and conditionally notifies the game layer through the pointer at `+0xC18`. It also copies/resets state involving `+0xA70`, `+0x7E0`, `+0x938`, `+0x930), `+0x989), `+0xA01), `+0x7C1), `+0x993), `+0x999), and `+0x978`. The helper side effects still need cross-reference analysis; do not implement this from offsets alone.

### ringJump — 0x0073BC08
A 2,924-byte routine with a `RingObject*` argument and a boolean argument. It accesses the ring object at entry, checks player state at `+0x998), and invokes gravity/state helpers including `flipGravity` (`0x0072E7D8`) and game-layer gravity handling (`0x00959B0C`). It has repeated calls to `0x006EF480` and state/event helpers. This is a trigger-driven jump/interaction path, not a simple impulse setter. Need inspect argument flow and ring type/flags before porting.

### spiderTestJumpY / spiderTestJumpX
Both routines are 2,756-byte bodies with nearly identical 691-line instruction listings and matching major helper families. Both gate on `+0x998` and `+0xA02`, access compact state bytes around `+0x154`–`+0x170), and use a shared set of helper targets (notably `0x00BD402C`, `0x00BCEBFC`, `0x00BD404C`, `0x006A6890`, `0x006CF578`, and `0x0072447C`). Their names and entry signatures establish separate X/Y spider tests; the identical body sizes and shared call structure suggest a paired implementation, but do not assume they are interchangeable. Their vector/coordinate and object-query arguments need to be traced independently.

## Cross-reference implications for the existing C++ port

The current `PlayerUpdatePort::update` in `src/gameplay/player_update.cpp` deliberately leaves `updateJump`, vertical physics, `updateMove`, and position-delta branches as callbacks. That boundary is correct for now: this assembly batch confirms those paths contain many mode-dependent side effects and helper calls that the current generic `PlayerState` cannot represent yet.

The existing `updateJumpVariables` byte-copy port at `src/gameplay/player_object_update_jump_variables.cpp` is a separate small routine and must not be mistaken for the full `updateJump` implementation.

## Typed reconstruction plan — grouped work, not one-function-at-a-time

1. **Field/ABI map pass:** combine instruction reads/writes from all six routines with the existing member-access CSV, successful decompilations, and Geode 2.2081 binding declarations. Record offset, access width, read/write sites, callers, and confidence. Do not assign names from one function alone.
2. **Helper semantics pass:** export exact prototypes, instruction bodies, and caller argument setup for the recurring helpers listed above. Prioritize `0x00723F78`, `0x00723F90`, `0x00722AD0`, `0x00722B10`, `0x00725304`, `0x0072A060`, `0x0072447C`, and the ring/spider helper families.
3. **Control-flow recovery pass:** split `updateJump` and `updateMove` into basic blocks, annotate branch predicates and state transitions, then compare with `PlayerObject::update` caller setup and the collision/ground response routines.
4. **Porting pass:** implement the complete movement state machine behind a typed `PlayerMotionController` only after the field map and helper contracts are supported. Keep presentation, audio, events, and Axmol calls behind adapters. Add deterministic fixtures for normal, upside-down, mini/scale, dash, platformer, spider, ring, and moving-platform cases.
5. **Integration pass:** connect the validated controller to the recovered game-layer substep order. Do not change TPS or split dependent player state across worker threads during this reconstruction.

## Explicit non-claims

- This document is static reverse-engineering evidence, not a finished movement implementation.
- No formulas or member names are guessed from offsets.
- No gameplay equivalence, Axmol integration, Android shared-library build, APK, or device test is claimed.
- The existing 23-unit gameplay archive remains a partial engine-independent library, not a complete restored game.

## Next large batch

Continue with a helper/XREF + field-layout batch for the six routines above, and recover the full caller/branch context for `updateJump` and `updateMove`. In parallel, map the collision response family (`collidedWithObjectInternal`, `hitGround`, directional contact updates) against the typed movement state. Only then replace the callback seams with source-backed implementations.


## Second-pass helper resolution (cross-checked against the original functions.csv and decompiled helper bodies)

The helper address names materially sharpen the interpretation of the movement assembly:

| Android VA | Resolved function | Relevance |
|---|---|---|
| `0x00722AD0` | `PlayerObject::setYVelocity(double,int)` | Used repeatedly by `updateJump`, ring and spider paths. |
| `0x00722B10` | `PlayerObject::addToYVelocity(double,int)` | Adds to the stored vertical velocity through `setYVelocity`. |
| `0x00723F90` | `PlayerObject::flipMod()` | Returns +1 or -1 according to gravity flag `+0x997`. |
| `0x00723F78` | `PlayerObject::gameEventTriggered(int,int)` | Forwards events through game-layer pointer `+0xC18`; no-op if absent. |
| `0x00725304` | `PlayerObject::playerIsFallingBugged()` | Falling predicate with alternate paths for orientation/other flags. |
| `0x007252D0` | `PlayerObject::playerIsFalling(float)` | Compares stored Y velocity `+0x978` against threshold, inverted when `+0x997` is set. |
| `0x007253BC` | `PlayerObject::isFlying()` | Mode predicate used by jump logic. |
| `0x00723198` | `PlayerObject::getModifiedSlopeYVel()` | Reads `+0xA70`, `+0x580`, and `+0x98C` to derive a slope-adjusted Y velocity. |
| `0x00722CDC` | `PlayerObject::incrementJumps()` | Jump-count state update. |
| `0x00726638` | `PlayerObject::isInNormalMode()` | Mode predicate used by both movement and jump. |
| `0x00726688` | `PlayerObject::animatePlatformerJump(float)` | Presentation-side platformer jump animation. |
| `0x0072A2C4` | `PlayerObject::doReversePlayer(bool)` | Reverse-player state transition, sprite/art updates and rotation handling. |
| `0x0072447C` | `PlayerObject::reverseMod()` | Returns +1 or -1 based on reverse flag `+0x99A`. |
| `0x0072ADF8` | `PlayerObject::playDynamicSpiderRun()` | Spider movement animation path. |
| `0x00734B88` | `PlayerObject::spiderTestJump(bool)` | Higher-level spider jump wrapper; calls internal test and emits event 0x12. |
| `0x0072A060` | `PlayerObject::placeStreakPoint()` | Called by gravity flip; presentation/streak side effect. |
| `0x00729C40` | `PlayerObject::updatePlayerScale()` | Scale update during gravity change. |
| `0x0072683C` | `PlayerObject::updatePlayerArt()` | Art update during gravity change. |
| `0x007295B0` | `PlayerObject::activateStreak()` | Streak presentation. |
| `0x00722EF8` | `PlayerObject::resetCollisionLog(bool)` | Collision-log reset during gravity change. |
| `0x00959B0C` | `GJBaseGameLayer::flipGravity(PlayerObject*,bool,bool)` | Game-layer side of gravity inversion, called repeatedly by ringJump. |
| `0x009589AC` | `GJBaseGameLayer::staticObjectsInRect(CCRect,bool)` | Spider tests query nearby static objects. |
| `0x00959440` | `GJBaseGameLayer::damagingObjectsInRect(CCRect,bool)` | Spider tests also query nearby damaging objects. |
| `0x0097F874` | `GJBaseGameLayer::checkCameraLimitAfterTeleport(PlayerObject*,float)` | Called in spider test paths. |

### Confirmed velocity semantics

The decompiled helper bodies establish:
- `setYVelocity` stores the vertical velocity at byte offset `+0x978`. It first truncates the input to an integer and, when fractional, reconstructs the fractional part using binary constant `DAT_00722B00`. Do not replace this with a plain assignment until the constant and exact floating-point behavior are reproduced.
- `addToYVelocity` is exactly a read-modify-write: current `double` at `+0x978` plus the incoming delta, passed through `setYVelocity`. Therefore every call inherits the integer/fraction normalization above.
- `flipMod` returns +1 when `+0x997 == 0`, otherwise -1.
- `reverseMod` returns +1 when `+0x99A == 0`, otherwise -1.
- `playerIsFalling(float threshold)` compares `+0x978` to the threshold with the comparison direction reversed under gravity flag `+0x997`.
- `playerIsFallingBugged` takes a different branch when any of `+0x99B`, `+0xB40`, `+0x99C`, or `+0x549` is set; otherwise it uses `+0x7A8`, `+0xA69`, and gravity flag `+0x997`. Keep it as its own predicate; do not collapse it into `playerIsFalling`.

This resolves the key interpretation of `+0x978) as the vertical-velocity storage used by the recovered helper, and `+0x997) as the gravity-direction flag used by the sign modifier. It does **not** resolve all other offsets in the six large functions.

### Spider test implications

The X and Y spider-test routines are not just arithmetic jump helpers. Their resolved calls show both perform:
- Iteration over Cocos `CCArray` collections (`count`, `objectAtIndex`);
- nearby-object queries through `staticObjectsInRect` and `damagingObjectsInRect`;
- rectangle construction/intersection and min/max coordinate tests;
- portal Y-limit queries;
- gravity inversion and velocity changes;
- circle-wave, sprite/action, particle, and player-flash effects;
- camera-limit checks after teleport-like repositioning.

Thus the correct port boundary is a deterministic geometry/object-query core plus explicit callbacks for game-layer queries, state transitions, and presentation. A pure mathematical spider-jump replacement would omit a large part of the original behavior.

### Updated priority order for implementation

1. Implement and unit-test the now-resolved velocity primitives (`setYVelocity`, `addToYVelocity`, `flipMod`, `reverseMod`, falling predicates), preserving the integer/fraction normalization constant exactly.
2. Build a typed field map for `+0x978`, `+0x997`, `+0x99A`, and the shared movement flags using all six routines and the member-access CSV.
3. Recover `updateJump` control-flow regions around the verified velocity helper calls; separate core state/math from event and animation calls.
4. Recover `updateMove` regions around reverse-player, platformer exit, spider-run, and rotation helpers; identify which temporary container paths are string/animation state and which affect gameplay.
5. Reconstruct spider X/Y tests as a paired object-query pipeline with source-backed geometry tests and game-layer adapter contracts.
6. Only then replace the existing generic callbacks in the production gameplay controller.


## Binary/address consistency audit — resolved

The Ghidra project uses an image base of `0x00100000`, while the ELF program headers use virtual address zero. Thus the corresponding ELF VA is:

`ELF_VA = Ghidra_VA - 0x00100000`

The initial mismatch was caused by comparing the Ghidra address directly against the ELF VA. After applying the image-base adjustment:
- Ghidra `0x00722AD0` maps to ELF `0x00622AD0`, which disassembles as `PlayerObject::setYVelocity(double)`.
- Ghidra `0x00734C40` maps to ELF `0x00634C40`, which begins with the preserved `PlayerObject::updateJump(float)` prologue.
- Ghidra `0x0072B290` maps to ELF `0x0062B290`, which begins with the preserved `PlayerObject::updateMove(float)` prologue.

### Recovered setYVelocity quantization constant and exact operation

The matching ELF literal at ELF VA `0x00622B00` (Ghidra VA `0x00722B00`) is the IEEE-754 double `1000.0`.

The ARM64 sequence for `PlayerObject::setYVelocity` is:
1. `fcvtzs w1,d0`: convert the input double to a signed integer, truncating toward zero.
2. `scvtf d1,w1`: convert that integer back to double.
3. If the input differs from that integer, subtract the integer part.
4. Multiply the fractional remainder by `1000.0`.
5. `frinta`: round the scaled fraction to an integer using round-to-nearest, ties-away-from-zero.
6. Divide by `1000.0), add the integer part, and store the result as a double at `this+0x978`.

Therefore `setYVelocity` quantizes the fractional part to the nearest 0.001, with ties away from zero. `addToYVelocity` loads the current double at `+0x978`, adds the incoming double, and tail-branches to `setYVelocity`, so it applies the same quantization.

### ABI correction

The raw ARM64 confirms `x0=this` and `d0=velocity` for `setYVelocity` and `addToYVelocity`. The 2.2081 Geode binding declares the real member signatures as `setYVelocity(double velocity, int type)` and `addToYVelocity(double yVelocity, int type)`. Register `w1` carries the `type` argument, but the observed ARM64 bodies do not use it: `setYVelocity` overwrites `w1` with the integer conversion of `d0`, and `addToYVelocity` does not use the type before tail-branching. The Ghidra C-like output incorrectly models the second parameter as the object pointer in its expression; use the binding signature for the source-level prototype and the ARM64 register flow for the actual implementation.

This resolves the earlier address discrepancy and the `DAT_00722B00` constant. No binary mismatch is indicated by this check.


### Additional exact movement helper: getCurrentXVelocity

The matching ELF disassembly at ELF VA `0x00622B1C` (Ghidra VA `0x00722B1C`) resolves another important helper called by the original `PlayerObject::update`:
- If byte flag `this+0xB40` is nonzero, return the stored double at `this+0xAC8`.
- Otherwise, load float `this+0x9CC`, convert it to double, load double `this+0x798`, multiply in double precision, and return that result.

This confirms the exact branch already represented by `PlayerMoveDeltaMath::currentXVelocity` in `src/gameplay/player_move_delta.cpp`. It also clarifies that `+0xAC8` is the alternate current-X-velocity source under `+0xB40), without assigning broader names to those flags.

### Existing code cross-check

The current branch already contains source-backed implementations for:
- `PlayerCollisionContacts::setYVelocity/addToYVelocity` with the 1000.0 scale and nearest/ties-away quantization;
- `PlayerFallPredicates::isFalling/isFallingBugged`;
- `PlayerMoveDeltaMath::currentXVelocity` and the initial `updateMove` delta-scaling prefix;
- a partial `PlayerJumpVelocityMath` path for the non-flying branch, including the constants `0.9581990242f` and `0.6000000238f`.

These are useful verified subroutines, but they do not amount to full `updateMove` or `updateJump` parity. The next implementation should expand from these proven primitives rather than duplicate or replace them.


## Geode 2.2081 signature cross-check

The exact `bindings/2.2081/GeometryDash.bro` class declaration confirms the Android-independent source-level method prototypes:
- `double getCurrentXVelocity()`
- `void setYVelocity(double velocity, int type)`
- `void addToYVelocity(double yVelocity, int type)`
- `void flipGravity(bool flip, bool noEffects)`
- `void ringJump(RingObject* object, bool skipCheck)`
- `void spiderTestJump(bool dynamic)`
- `void spiderTestJumpInternal(bool dynamic)`
- `void spiderTestJumpX(bool dynamic)`
- `void spiderTestJumpY(bool dynamic)`
- `void startDashing(DashRingObject* object)`
- `void togglePlayerScale(bool enable, bool noEffects)`
- `void toggleSwingMode(bool enable, bool noEffects)`
- `void toggleSpiderMode(bool enable, bool noEffects)`
- `void toggleFlyMode(bool enable, bool noEffects)`
- `void toggleDartMode(bool enable, bool noEffects)`
- `void toggleBirdMode(bool enable, bool noEffects)`
- `void toggleRollMode(bool enable, bool noEffects)`
- `void toggleRobotMode(bool enable, bool noEffects)`

The Geode binding is used here for names, parameter types, and member prototypes only. Its Windows/macOS/iOS/M1 addresses are not Android ARM64 addresses and must not be copied into native Android hooks.
