# PlayerObject::updateJump instruction-level reconstruction

Source: Geometry Dash 2.2081 ARM64 `libcocos2dcpp.so`, APK-analysis artifact 17808611257.
Entry: ELF VA `0x00634C40`; Ghidra mapped address `0x00734C40`. Ghidra addresses in this export carry a +0x100000 bias. The complete raw instruction stream is `Ghidra-Decompilation/libcocos2dcpp/disassembly/0x734c40_updateJump.asm.txt` (4,224-byte function body).

## Literal constants recovered from the original ELF

The PC-relative literal addresses printed by Ghidra also use the +0x100000 mapping. The values below were read from the original ELF at the corresponding address minus 0x100000; float/double types are retained as used by the instructions.

| Ghidra literal | ELF VA | Type | Value |
|---|---:|---|---:|
| 0x00735CFC | 0x00635CFC | float | 0.9581990242 |
| 0x00735D00 | 0x00635D00 | float | 0.8000000119 |
| 0x00735D04 | 0x00635D04 | float | 0.6000000238 |
| 0x00735D08 | 0x00635D08 | float | 0.8999999762 |
| 0x00735D0C | 0x00635D0C | float | 9999.0 |
| 0x00735D10 | 0x00635D10 | float | -7.5294117928 |
| 0x00735D14 | 0x00635D14 | float | 9.4117641449 |
| 0x00735D18 | 0x00635D18 | float | 0.8500000238 |
| 0x00735D1C | 0x00635D1C | float | 1.2000000477 |
| 0x00735D20 | 0x00635D20 | float | 0.4000000060 |
| 0x00735D24 | 0x00635D24 | float | 57.2957801819 |
| 0x00735D28 | 0x00635D28 | float | 80.0 |
| 0x00735D2C | 0x00635D2C | float | 40.0 |
| 0x00735D34 | 0x00635D34 | float | 1000.0 |
| 0x00735D40 | 0x00635D40 | double | 0.6000000238 |
| 0x00735D48 | 0x00635D48 | float | 0.1 |
| 0x00735D50 | 0x00635D50 | double | 0.0500000045 |
| 0x00735D58 | 0x00635D58 | float | -6.4 |
| 0x00735D60 | 0x00635D60 | double | 1.4 |

The values are binary evidence, not yet assigned semantic names. In particular, do not label every constant as a jump impulse: the routine uses distinct constants across mode, gravity, and state branches.

## Reconstructed control-flow regions

The following is a branch map, not a replacement implementation. Addresses are Ghidra mapped addresses.

1. **Entry gates and state bookkeeping (0x734C40–0x734D0C).**
   - Reads mode/state bytes at +0xAD0/+0xAD1 and conditionally derives the local branch flags from +0xAD2.
   - The +0xB40 and +0x988 combination can bypass the main body.
   - Initializes +0x970 from the +0x999 state, calls helper 0x005D97A0, and updates +0x968/+0x96C counters using binary float literals.
   - +0x995 gates an additional +0x95E condition before the main +0x993 mode dispatch.

2. **Non-flying jump/update path (0x734D10 onward).**
   - Uses +0x993, +0xB54 and +0x9C8 to select mode-dependent scaling; +0x9C8 is compared to exactly 1.0f.
   - Calls `isFlying` (Ghidra 0x7253BC). A true result branches to the separate flying path at 0x734F24.
   - Normal path checks +0xB29/+0xB2B/+0x5E4, updates +0xB0C, and evaluates several jump-state flags (+0x999, +0x996, +0x9BC, +0x9F4).
   - Uses `playerIsFallingBugged` (0x725304) and, on selected branches, compares the difference between +0xA70 and +0x9E8 against the double literal 0.0500000045.

3. **Gravity-aware velocity and rotation branches (0x734DFC–0x735124).**
   - Scales a delta by +0xB54, the incoming frame delta, `flipMod` (0x723F90), and branch-specific literals before applying velocity changes.
   - Calls `addToYVelocity` (0x722B10) and `setYVelocity` (0x722AD0) with distinct branch tags/arguments. The velocity field is the double at +0x978.
   - Applies a lower clamp in the non-flipped branch and uses `playerIsFalling(-0.25f)` (0x7252D0) to select a rotation action (0x7255F8) under additional mode/state gates.
   - A second `playerIsFallingBugged` check controls later branches; +0x997 selects different velocity comparisons and clamp paths.

4. **Flying-specific path (0x734F24 and branches through 0x735Bxx).**
   - Uses +0x9C8, +0x997 and the +0x978 vertical velocity to choose direction-sensitive thresholds.
   - Includes separate handling for +0x991/+0x992, +0x95D, +0x92A, +0x994 and +0x99C.
   - Several thresholds are divided by the +0x9C8 scale; the branch constants include 8.0f, 6.4f and values loaded from the literal table. Comparisons preserve float-to-double conversions visible in the instruction stream.
   - +0x99C can invoke `flipGravity` (0x72E7D8), clear +0x95E, update vertical velocity, and emit event 20 when the event manager at +0xC18 is present.
   - Mode-specific acceleration and damping are not one shared impulse; distinct paths use different constants and the +0xB54 frame modifier.

5. **Jump activation, counters, and effects (0x73564C–0x7358xx).**
   - A state transition clears/sets +0x9E4, +0x9F4, +0x999, +0x95E, +0x974 and resets the double at +0x810.
   - Uses +0x968 minus +0x96C to distinguish a sentinel value 0xD5; +0xB28 and horizontal state (+0x9CC, +0x798, +0xAC8) can change +0xB0C and a scaling accumulator.
   - Applies additional velocity changes, including the slope helper `getModifiedSlopeYVel` (0x723198), then invokes jump bookkeeping `incrementJumps` (0x722CDC).
   - May run rotation actions, query normal mode (0x726638), emit game events (0x723F78), and update gravity state. These are separate presentation/gameplay side effects and must retain their branch guards.

6. **Exit and state snapshots (0x735330–0x735374).**
   - Copies +0x95D into +0x95F and +0x974 into +0x960 before the normal return path.
   - The function also checks a global singleton guard before returning; exceptional cleanup paths around 0x7353xx–0x7354xx manage temporary reference-counted objects.

## Confirmed helper semantics available for composition

- `playerIsFalling(float)`: ELF VA 0x006252D0. Normal gravity compares vertical velocity < threshold; flipped gravity compares -threshold < vertical velocity.
- `playerIsFallingBugged()`: ELF VA 0x00625304. Has the collision-aware threshold branch and the separate float/double precision-asymmetric branch.
- `isFlying()`: returns true when any of +0x991, +0x992, +0x994, +0x99C is set.
- `flipMod()`: returns +1 normally and -1 when +0x997 is set.
- `addToYVelocity` adds to the double at +0x978 and tail-branches to `setYVelocity`. The original `setYVelocity` at ELF VA 0x00622AD0 uses `FCVTZS` (signed 32-bit truncation/saturation) for the integer part, multiplies the fractional remainder by the double literal 1000.0 at ELF VA 0x00622B00, applies `FRINTA` (nearest, ties away from zero), divides by 1000.0, and stores the result at +0x978. The C++ quantizer was corrected to this instruction behavior.
- `incrementJumps()`: only updates PlayLayer jump accounting when +0x7C4 is set, then sets +0xA58.

## C++ translation plan and boundaries

- Translate each region into explicit named predicates and state transitions, keeping the original byte/float/double widths.
- Keep the flying path separate from the non-flying path. Preserve branch priority and early exits.
- Reuse the tested fall predicates and velocity quantizer; do not duplicate their math.
- Map raw offsets to named fields only after confirming each field's role from additional routines/call sites.
- Keep event dispatch, rotation actions, slope handling, and PlayLayer accounting behind typed callbacks until their engine-facing implementations are ported.
- No complete `updateJump` C++ implementation is claimed. The first non-flying velocity arithmetic slice is now represented in C++; see the exact register reconstruction below. Eligibility gates, flying mode, and jump/event side effects remain separate work.


## Cross-routine field mapping evidence

The following names are evidence-backed enough for the next typed-field pass; they are not inferred from updateJump alone.

| PlayerObject offset | Working semantic name | Cross-check evidence |
|---|---|---|
| +0x978 | vertical velocity | updateJump, update, setYVelocity/getYVelocity |
| +0xAC8 | platformer horizontal velocity | updateMove and getCurrentXVelocity return this field when +0xB40 is set |
| +0x9CC | time modifier | copyAttributes passes this float to updateTimeMod |
| +0x9C8 | player scale modifier | copyAttributes passes `(+0x9C8 != 1.0f)` to togglePlayerScale; scale-sensitive routines branch on it |
| +0xB54 | player speed multiplier | initialized to 1.0f, copied from checkpoint data at +0x1C0, and multiplied into normal/ball rotation speed and movement/jump calculations |
| +0x7A8 | falling/collision extent | playerIsFallingBugged and player fall predicate helpers |

These are semantic labels for the fields only. The mode flags and the many state bytes in updateJump still need independent mapping and must not be collapsed into one generic mode enum prematurely.


## First non-flying velocity branch: exact register setup

Raw instructions at Ghidra 0x00734D10–0x00734E20 (ELF 0x00634D10–0x00634E20) now support a more specific C++ slice:

- At 0x00734D10, S10 loads the float literal 0.9581990242 (ELF literal 0x00635CFC); S8 is initialized from S10.
- The routine reads PlayerObject +0xB54. If it is not exactly 1.0f, S8 is multiplied by +0xB54. If it is exactly 1.0f, the multiply is skipped.
- At 0x00734D58, S10 is loaded with 0.6000000238f (ELF literal 0x00635D04).
- On the non-flying branch, at 0x00734DF8–0x00734E20, the exact arithmetic order is S8 *= incoming S11; S8 *= flipMod(); S0 = S8 * S10; FNEG S0; FCVT D0,S0; call addToYVelocity.
- flipMod() returns +1 normally and -1 when +0x997 is set. The resulting double is passed through the already-ported addToYVelocity / setYVelocity quantizer.
- Added PlayerNonFlyingJumpVelocityInput and PlayerJumpVelocityMath::addNonFlyingBaseDelta to reproduce this register setup and float operation order. The constants are named kNonFlyingJumpBaseScale and kNonFlyingJumpBranchScale.
- Tests compare the C++ result to an independently written instruction-order expression for default speed, a non-unit +0xB54 speed multiplier, and flipped gravity.

Boundary: this function implements only the arithmetic after the original control flow has selected this non-flying path. It does not yet reproduce the eligibility gates at 0x00734D5C–0x00734DF4, the preceding playerIsFallingBugged / +0xA70−+0x9E8 time gate, or the later clamp/rotation/event branches. CI run #122 (ID 51774864979) verified this addition: Clang-Tidy completed for 30 translation units, all targets built, and CTest passed 15/15.


## Non-flipped velocity clamp continuation

- At Ghidra 0x00734E24–0x00734E48 (ELF 0x00634E24–0x00634E48), the code loads the double at +0x978 and compares it against the exact double -15.0.
- If the value is below -15.0, it calls setYVelocity with -15.0 and reason/tag 5. If the value is not below -15.0, it leaves the already-quantized value unchanged.
- The following rotation gate calls playerIsFalling(-0.25f). Rotation action 0x007255F8 is invoked only if the returned predicate is true and all observed byte gates are clear: +0x993, +0x996, +0x995, +0x708, +0x988, +0x648; when +0xB40 is set, +0x9E4 must also be clear. It then calls runRotateAction with arguments (1, 12).
- Added clampNonFlippedBaseVelocity as a pure C++ slice. It preserves the no-op path above the threshold and reuses the recovered setYVelocity quantizer only on the below-threshold path.
- CI #125 (run ID 51775055990) verified the clamp: 30 translation units analyzed, all targets built, and CTest passed 15/15. The rotation gate itself remains unported until the byte fields are independently named and represented in a typed state structure.


## Rotation gate represented as raw-offset state

- Added NonFlyingRotationGateState with the byte gates retained by original offsets rather than guessed semantic labels.
- shouldRunNonFlyingRotation reuses the exact PlayerFallPredicates::isFalling implementation with threshold -0.25f, then applies the observed skip gates in order: +0x993, +0x996, +0x995, +0x708, +0x988, +0x648; finally +0xB40 combined with +0x9E4.
- A true result means the engine adapter should call runRotateAction(1, 12). The C++ helper does not itself invoke engine animation or rotation APIs.
- Regression tests cover normal and flipped gravity, each major gate path, and the +0xB40/+0x9E4 paired condition.
- CI runs #126–#128 are validating this new gate; it is not marked verified until a run completes successfully.


## Jump activation state transition port

The activation block at Ghidra 0x00735648–0x007356DC (ELF 0x00635648–0x006356DC) is now represented by PlayerJumpActivationTransition:

- Entry guard: +0x9BC must be clear and the previously computed activation priority (w21) must be greater than or equal to +0xB40.
- Stores: clear +0x9E4, set +0x9F4, clear +0x999, +0x95E and +0x974, and write double 0.0 to +0x810.
- Conditional reset: because +0x9BC was proven clear, if +0xB2A is clear and +0xB0C is positive, clear +0xB0C and copy the 64-bit value at +0xA70 to +0xB10.
- Then compute the unsigned 32-bit difference +0x968 - +0x96C, compare it with sentinel 0xD5, and set +0x92A.
- PlayerJumpActivationResult exposes activation, counter difference, sentinel match, and whether +0xB0C was reset.
- CI #134 (run ID 51775666021) verified this state-transition slice: 32 C++ translation units, all targets built, and CTest passed 16/16.

This helper deliberately starts after the preceding branch logic has prepared w21; it does not claim to reconstruct the whole activation eligibility calculation or later velocity/effect paths.


## Jump counter accounting helper

- Decompilation of PlayerObject::incrementJumps at Ghidra 0x00722CDC confirms the wrapper is conditional on byte +0x7C4.
- If +0x7C4 is clear, it returns without changing +0xA58 or invoking PlayLayer.
- If +0x7C4 is set, it obtains PlayLayer through GameManager::sharedState(), calls PlayLayer::incrementJumps(), then sets PlayerObject +0xA58 to 1.
- Added PlayerJumpAccounting with an explicit PlayLayer callback seam; the helper sets +0xA58 after the callback slot, preserving the original call order.
- CI #138 (run ID 51775788969) verified the implementation and registered test: 34 translation units analyzed, all targets built, CTest passed 17/17.


## Flying gravity-flip branch slice (pending CI)

- In the flying path, Ghidra 0x007354A4–0x00735504 (ELF 0x006354A4–0x00635504) first requires +0x99C, +0x95E and +0x95D to be set.
- It converts the current double vertical velocity at +0x978 to float, clears +0x95E, computes new gravity as old +0x997 XOR 1, and calls flipGravity(newGravity, true).
- The literal at Ghidra 0x00735D00 (ELF 0x00635D00) is float 0.8000000119. The path multiplies the float-converted vertical velocity by this literal, converts the result back to double, and calls setYVelocity with reason 10.
- If +0xC18 (event manager) is non-null, it then dispatches gameEventTriggered(20, 0).
- Added FlyingGravityFlipTransition with callback seams for flipGravity, setYVelocity and event dispatch; tests assert the float arithmetic and callback order. CI #140–#142 are validating this slice; it is not marked verified until a run completes successfully.


## Targeted Ghidra recovery run 51990002252 — normalized P-code evidence

The second-pass recovery workflow completed successfully on 2026-12-26. It targeted this function at Ghidra address 0x00734C40 and exported:

- Full raw ARM64 assembly (27,689 bytes).
- Normalized High P-code (483,078 bytes) in `0x00734c40_updateJump_normalize.pcode.txt`.
- Before/after local-variable metadata (784 bytes each).
- Caller/callee cross-references (2,365 bytes).

The recovery summary reports `FINAL_STATUS PCODE`, not C. The original C decompiler still did not emit C source, and the local-type reset count was zero. This confirms the previous size-lock recovery attempt did not unlock C output; however, the normalized P-code is a much richer control/data-flow representation than assembly alone. It is suitable for basic-block, branch, memory-offset, and helper-call reconstruction.

P-code entry signature: `undefined updateJump(PlayerObject * this, float param_1)`. The P-code listing retains original instruction addresses and operations such as LOAD, STORE, FLOAT_MULT, FLOAT2FLOAT, MULTIEQUAL, and CBRANCH. Keep float/double widths and branch destinations intact when translating it. Do not treat P-code temporaries as source-level variables without data-flow validation.

Artifact: workflow run https://github.com/tiromixo2013-netizen/Falkana-GD/actions/runs/51990002252 (artifact `falkana-targeted-ghidra-recovery-51990002252`). The normalized P-code artifact is the authoritative new evidence for the next updateJump translation slices; the earlier instruction-level reconstruction above remains the semantic map, not a complete function body.
