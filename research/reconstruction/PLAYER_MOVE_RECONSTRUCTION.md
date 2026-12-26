# PlayerObject::updateMove(float) reconstruction

Source: original Geometry Dash 2.2081 ARM64 library, analysis artifact 17808611257.
Ghidra addresses include a +0x100000 import bias. Subtract 0x100000 to obtain ELF virtual addresses.

## Function identity

- ELF VA: 0x0062B290
- Ghidra address: 0x0072B290
- ELF symbol: `PlayerObject::updateMove(float)`
- ELF symbol size: 5,512 bytes
- Ghidra function body: 5,224 bytes
- Raw instruction listing: `Ghidra-Decompilation/libcocos2dcpp/disassembly/0x72b290_updateMove.asm.txt`

## Confirmed entry-time scaling

At Ghidra 0x0072B2A8–0x0072B2E0 (ELF 0x0062B2A8–0x0062B2E0):

1. Load float `this + 0x9CC`, convert it to double.
2. Load double `this + 0x798`.
3. Multiply the converted float by the double. This is the base movement delta passed through the routine.
4. If byte `+0x988` is set, byte `+0x67C` is clear, and byte `+0x990` is clear, take the alternate path at 0x0072B998:
   - load float `+0x5E0`;
   - call `cosf`;
   - convert the float result to double;
   - multiply the base delta by that cosine.
5. Otherwise the cosine multiplier is not applied.

Added `PlayerMoveDeltaMath` to implement this exact prefix with raw-offset inputs and tests for each gate. It intentionally does not claim to calculate the full horizontal displacement or update the player mode.

## Confirmed state and field accesses

The function reads and/or writes the following fields. These are raw offsets; do not assign friendly semantic names without cross-routine confirmation:

- `+0xAC8`: double read as the current movement value and repeatedly updated by the routine.
- `+0x9CC`: float input to the movement time scaling.
- `+0x798`: double input to the movement time scaling.
- `+0x5E0`: float passed to cosf in the conditional entry path.
- `+0xAF8`, `+0xAD0`, `+0xAD1`, `+0xAD2`: early branch selectors.
- `+0x9E4`, `+0xB29`, `+0xB2A`, `+0xB2B`, `+0xB0C`, `+0xB10`: state/counter/timer gates in the movement adjustment paths.
- `+0xAE0`, `+0xAE4`, `+0xAE8`, `+0xAE9`, `+0xAF0`, `+0xB28`, `+0xB64`: movement state/accumulator flags and values updated in separate branches.
- `+0x993`, `+0x995`, `+0x996`, `+0x997`, `+0x988`, `+0x989`, `+0x991`, `+0x992`, `+0x99A`, `+0x99B`, `+0x9BC`, `+0x708`, `+0x709`: mode, reverse, animation, and eligibility checks. Several of these are independently used by existing helper routines, but the full meaning of each branch is not yet established.

## Recovered helper call graph

The updateMove body contains these meaningful PlayerObject / sprite calls:

| Ghidra target | Helper |
|---|---|
| 0x0072ADF8 | `PlayerObject::playDynamicSpiderRun()` |
| 0x00726638 | `PlayerObject::isInNormalMode()` |
| 0x00723F90 | `PlayerObject::flipMod()` |
| 0x00722D14 | `PlayerObject::exitPlatformerAnimateJump()` |
| 0x007255F8 | `PlayerObject::runRotateAction(bool,int)` |
| 0x007253E0 | `PlayerObject::convertToClosestRotation(float)` |
| 0x00725A28 | `PlayerObject::updateRotation(float,float)` |
| 0x0072A2C4 | `PlayerObject::doReversePlayer(bool)` |
| 0x00720F68 | shared-pointer release helper used on a vector/string path |
| 0x00671608 | `CCAnimatedSprite::tweenToAnimation(std::string,float)` |
| 0x006712E0 | `CCAnimatedSprite::runAnimation(std::string)` |

Other calls in the body are C++ string/vector support, `memcmp`, `cosf`, `rand`, and shared-pointer lifetime helpers. Those should not be misidentified as gameplay algorithms.

## Important branch regions

- 0x0072B2A8–0x0072B2E0: entry delta scaling and optional cosine multiplier.
- 0x0072B2F0–0x0072B4A0: early mode/state selection and movement adjustment setup.
- 0x0072B4A0–0x0072B5BC and 0x0072BD5C–0x0072BE20: two similar object/animation string-vector paths; these include vector validation, comparisons, and sprite animation updates.
- 0x0072B5BC–0x0072B798: movement-value adjustment, speed/curve calculations, and writes to +0xAC8 and associated state.
- 0x0072B798–0x0072B8B8: mode/rotation/reverse-related gates; includes `isInNormalMode`, `flipMod`, virtual rotation getter/setter calls, and possible rotation/action transitions.
- 0x0072BAF0–0x0072BB28: reverse-state transition using `doReversePlayer(false/true)`, possible `exitPlatformerAnimateJump()`, and a subsequent normal-mode query.
- 0x0072BE24–0x0072BF20: random-driven/rotation adjustment continuation, with `convertToClosestRotation` and `updateRotation`.
- 0x0072B8B8–0x0072B904: final writeback of the current movement value to +0x9B8 in the non-`+0xAF8` path, stack canary check, and return.

These regions are address windows, not fully reconstructed source-level blocks. Branches jump between them, so a future port must preserve the CFG rather than translate them as a simple linear sequence.

## Current C++ boundary

- Implemented: the entry-time delta calculation only, in `player_move_delta.hpp/.cpp`.
- Not yet implemented: the complete +0xAC8 movement-value update, all mode-specific branches, state resets, reverse transitions, spider/ball/normal-mode behavior, rotation, animation selection, and virtual position/rotation calls.
- Existing `PlayerUpdatePort` calls a supplied updateMove callback; it is orchestration only and does not implement this original routine.
- No complete `updateMove` parity is claimed. Next work is to map the +0xAC8 arithmetic branches and their exact float/double constants, then model each mode branch separately and test against the ARM64 instruction order.


## Cross-routine confirmation of horizontal velocity selection

Decompilation of `PlayerObject::getCurrentXVelocity()` at Ghidra 0x00722B1C (ELF 0x00622B1C) confirms:

- If byte `+0xB40` is clear, return `double(float(+0x9CC)) * double(+0x798)`.
- If byte `+0xB40` is set, return the stored double at `+0xAC8`.

The same stored `+0xAC8` value is written by `updatePlayerForce` when `+0xB40` is set; that routine also marks `+0xB64`. This cross-check supports calling +0xAC8 the stored X-velocity field, while the exact semantic name of +0xB40 remains intentionally open.

Added `PlayerMoveDeltaMath::currentXVelocity` with tests for both branches. The entry delta helper and current-X-velocity selector are separate because updateMove's entry delta and the virtual velocity getter are related but not interchangeable.


## Reverse-player transition extracted from updateMove call sites

The helper called from updateMove at Ghidra 0x0072BB0C and 0x0072BFCC is `PlayerObject::doReversePlayer(bool)`, Ghidra 0x0072A2C4. Its companion `reverseMod()` at 0x0072447C returns +1 when +0x99A is clear and -1 when it is set.

The C++ transition preserves the observed sequence:

1. Save old +0x99A and write the requested new value.
2. If the value changed, set +0x9A0 to 2. If +0x994 is set, request fade-out dart streak creation.
3. Compute sprite X scale as `(+0x99B ? -1 : +1) * reverseMod()`.
4. Write the sprite mirror byte at the object referenced by +0x790, then set sprite X scale, update player glow, and update player art.
5. If +0x950 and +0x994 are both set and the reverse flag changed, reset HardStreak and place a streak point.
6. If +0x993 is set, request `runRotateAction(true, 1)`.

Added `PlayerReverseTransition` with explicit callbacks and regression tests for changed/unchanged state, streak gates, sign composition, and callback order. This ports the state transition and engine call sequence; actual Cocos sprite/streak rendering remains an adapter responsibility.


CI verification: run #154 (ID 51776761998) analyzed 40 C++ translation units, built all targets including `falkana_player_reverse_transition_tests`, and passed CTest 20/20. The same run still reported the separate, subsequently fixed Clang-Tidy warning in the earlier scalar `currentXVelocity` signature.


## Reconstructed damping subpaths (instruction-level)

Two independently gated paths use the same binary rate literal, but update different state:

### Stored X-velocity damping

At 0x0072BA74–0x0072BA9C:

1. Negate the double rate literal at 0x0072C820 (0.2).
2. Multiply by the current double value in the velocity register.
3. Multiply by the incoming double frame delta.
4. Select multiplier 0.15 when either byte +0xAF8 or +0xB28 is set; otherwise select 1.0.
5. Use `FMADD` to add the scaled delta to the current value and store the result to +0xAC8.

This is a multiplicative damping step, not a fixed subtraction: `v' = fma((-0.2 * v) * dt, multiplier, v)`. The implementation uses `std::fma` to preserve the ARM64 fused multiply-add's single-rounding behavior.

### Acceleration accumulator damping

At 0x0072B754–0x0072B798:

1. Load float +0xAE4 and convert to double.
2. Apply the same negative 0.2 rate and frame delta.
3. Use multiplier 0.15 when +0xAF8 or +0xB28 is set; otherwise 1.0.
4. Use `FMADD`, convert the result back to float, and store it to +0xAE4.
5. If the absolute stored float is below 1.0, clear byte +0xAE0; otherwise leave the flag set.

Added `PlayerMovementDamping` with separate velocity and float-accumulator APIs and regression tests for both multiplier branches and the +0xAE0 threshold. The module is deliberately limited to these exact arithmetic slices; it does not infer the preceding control-flow eligibility gates or claim full updateMove behavior.


## Main stored-velocity increment slice

At 0x0072B6D8–0x0072B700, the updateMove routine applies a conditional base-velocity scale before the fused increment:

- The 0.8 multiplier at literal 0x0072C858 is applied only when +0x988 is set, +0xB08 is clear, signed counter +0xB0C is positive, and +0x990 is clear.
- Otherwise the current +0xAC8 value is retained as the base.
- The selected acceleration value in D13 is multiplied by the direction value in D4 (the upstream branch prepares +1.0 or -1.0).
- `FMADD D0,D13,D4,D0` adds that signed acceleration to the base and stores the new double at +0xAC8.

Added `PlayerVelocityStep` with these four exact gates, the optional 0.8 base scaling, and `std::fma` for the original fused operation. The upstream calculation that chooses D13 (including the curved-angle/slope cases and its caps) remains a separate unfinished slice; this module accepts that selected acceleration as an explicit input rather than guessing it.


## Targeted Ghidra recovery run 51990002252 — normalized P-code evidence

The second-pass recovery workflow completed successfully on 2026-12-26. For `PlayerObject::updateMove(float)` at Ghidra address 0x0072B290 it exported:

- Full raw ARM64 assembly (34,834 bytes).
- Normalized High P-code (667,995 bytes) in `0x0072b290_updateMove_normalize.pcode.txt`.
- Before/after local-variable metadata (1,425 bytes each).
- Caller/callee cross-references (1,942 bytes).

The recovery summary reports `FINAL_STATUS PCODE`, not C; local-type reset count was zero. Thus the C decompiler failure remains, but the normalized P-code now exposes the complete operation stream, branch targets, memory loads/stores, and helper calls. Preserve this as the source for reconstructing the full CFG; do not linearize the address windows listed above or collapse mode-specific branches.

P-code entry signature: `undefined updateMove(PlayerObject * this, float param_1)`. The listing begins by reading +0x9CC (float), converting it to double, loading +0x798 (double), and multiplying them, matching the entry-time scaling already documented. It also preserves the optional cosine branch and the later +0xAC8 velocity state updates. The next implementation should partition the P-code into basic blocks and compare each recovered slice against the existing typed C++ helpers before adding new behavior.

Artifact: workflow run https://github.com/tiromixo2013-netizen/Falkana-GD/actions/runs/51990002252 (artifact `falkana-targeted-ghidra-recovery-51990002252`). This is new evidence, not a complete source-level implementation or a parity claim.
