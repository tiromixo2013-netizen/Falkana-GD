# Geometry Dash 2.2081 ARM64 Physics Findings

Source: lib/arm64-v8a/libcocos2dcpp.so extracted from the reference APK.
Analysis: Ghidra headless, targeted ARM64 disassembly fallback from run #3.
Artifact: geometry-dash-2.2081-native-physics-research, run 47226079205.
Branch: falkana-core.

## Confidence and limits
- The run completed successfully and exported targeted instruction listings.
- Ghidra's normalized C decompilation still failed for the priority functions. These are instruction-level observations, not recovered original C++.
- Object offsets are raw offsets from the ARM64 binary. They are not named fields and must not be copied into Falkana runtime code until mapped.
- The output did not include the raw ELF or referenced constant-pool bytes, so several floating-point constants remain unresolved.
- This document records verified control flow only; it does not claim full Geometry Dash physics recovery.

## updateJump — address 0x00734c40
- Receives a floating-point input in s0, preserved in s11; later multiplications use it as a time/delta-like scalar. Its exact unit is not established by this listing alone.
- Reads byte-sized state at offsets 0xad0, 0xad1, and 0xad2. When the first two are set, the third selects complementary boolean values in w21 and w22.
- Branches on flags at offsets 0xb40, 0x988, 0x999, 0x993, 0x995, 0x996, 0x997, 0x95d, and 0x95e, among others. Their field names are not recovered.
- Calls helpers whose exported ELF symbols identify them as isFlying (0x007253bc), playerIsFallingBugged (0x00725304), flipMod (0x00723f90), addToYVelocity (0x00722b10), setYVelocity (0x00722ad0), and runRotateAction (0x007255f8). This confirms that updateJump contains mode/state tests, explicit vertical-velocity changes, and rotation actions.
- Contains distinct branches based on byte 0x997 and double 0x978, including sign and threshold comparisons. This supports separate state-dependent movement/gravity handling, but does not identify every game mode.
- Writes state at offsets 0x96c and 0x968, and later flags around 0x95d–0x960.
- The routine extends through approximately 0x00735cbc. This export is an instruction listing, not a complete high-level reconstruction.

## ringJump — address 0x0073bc08
- Arguments arrive in x0, x1, and w2; w2 is normalized to a byte in w22.
- If x1 is non-null and the player byte at offset 0x998 is clear, the routine reads a 32-bit value at x1 + 0x384 and calls 0x007210ac. A false result takes an early-exit path unless the boolean argument permits continuation.
- It obtains a virtual type/value from the object through vtable slot +0x6f8 and compares it with 0x24 and 0x2e. Their exact object names are not proven here.
- It evaluates player flags at offsets 0x962, 0x9bc, 0x961, 0x963, 0x964, and 0x965 before proceeding.
- On the main path it sets byte 0x820, calls 0x006da66c, and, when pointer x20 + 0xc18 is non-null, dispatches event-like calls through 0x00723f78.
- Later branches call 0x0072e7d8 (flipGravity) and 0x00734b88, with further object-type-specific paths.
- Ring interaction is therefore not merely a vertical-velocity assignment: it has eligibility checks, object-type branches, state changes, event dispatch, and possible gravity-transition side effects.

## flipGravity — address 0x0072e7d8
- The second argument is converted to a byte and compared with the player's byte at 0x997; if unchanged, the routine returns without the main transition.
- On change, it calls 0x0072a060 (ELF symbol: PlayerObject::placeStreakPoint), writes the new value to 0x997, and conditionally dispatches event IDs 0x0a or 0x0b through 0x00723f78 (PlayerObject::gameEventTriggered) when x0 + 0xc18 is non-null.
- Copies the double at 0xa70 to 0x7e0, clears byte 0xa01, and zeroes doubles at 0x938 and 0x930.
- Depending on flags at 0x989, 0x988, and 0x7c1, it toggles byte 0x67c, calls resetCollisionLog (0x00722ef8), updatePlayerScale (0x00729c40), and updatePlayerArt (0x0072683c), and may scale the double at 0x978 by exactly 0.5.
- Additional branches call spawnPortalCircle (0x007239f8), activateStreak (0x007295b0), stopRotation (0x00722ecc), and runBallRotation2 (0x007245c8).
- A second function at 0x00959b0c wraps this transition for another object context. It calls 0x0072e7d8 and compares several state bytes between two player-like objects before optionally applying the inverse state. This suggests coordinated/dual-object gravity handling, but does not prove all dual-mode semantics.

## getModifiedSlopeYVel — address 0x00723198
1. Compute delta = double[player + 0xa70] - double[player + 0x580].
2. Compare delta with the constant at 0x00723210.
3. If the comparison takes the non-negative branch, return float[player + 0x98c] multiplied by 1.0.
4. Otherwise compute scaled = delta * 10.0.
5. Compare scaled with the constant at 0x00723208.
6. Multiply float[player + 0x98c] by the lesser of scaled and that constant.
The raw constant values and meanings of the three offsets are not included in this export, so the clamp's numerical value and full gameplay interpretation remain open.

## updateMove — address 0x0072b290
- Receives a floating-point input in s0 and reads a float at player + 0x9cc, then combines it with a double at player + 0x798.
- Branches on state bytes including 0x988, 0xaf8, 0xad1, 0xad0, 0x9e4, 0xb29, and 0xb2a.
- Visible instruction paths use constants including 0.5 and 1.5, and modify a double at 0xac8 in at least one branch.
- It has extensive mode/state-dependent paths and helper calls. Do not reduce it to a single generic horizontal-velocity update without analyzing the remaining branches and callees.

## Next analysis targets
1. Export raw bytes/constants around 0x00723208, 0x00723210, and updateJump's constant pool around 0x00735cfc–0x00735d60.
2. Analyze unresolved helper callees, especially 0x007210ac and 0x006da66c in ringJump, plus remaining updateJump/updateMove call targets.
3. Map ARM64 state offsets against class layouts/symbols before adding fields to Falkana.
4. Implement only behavior confirmed by multiple sources or fully understood instruction paths, with tests.

## ELF symbol cross-check

Ghidra's listing addresses are 0x100000 above the ELF symbol values in this analysis image. The exported ELF symbol table independently confirms these function identities: PlayerObject::updateJump, PlayerObject::ringJump, PlayerObject::flipGravity, PlayerObject::updateMove, PlayerObject::getModifiedSlopeYVel, PlayerObject::spiderTestJumpInternal, and GJBaseGameLayer::collisionCheckObjects. The wrapper at Ghidra address 0x00959b0c maps to GJBaseGameLayer::flipGravity (ELF address 0x00859b0c), not a second PlayerObject::flipGravity implementation.


## Run #4 — additional verified helper logic (2026-12-03)
Artifact: geometry-dash-2.2081-native-physics-research, run 47229470908.
The workflow completed successfully. The priority export contains 19 functions, including the following newly captured helper bodies. Ghidra's normalized C output still failed; observations below are derived from ARM64 instructions.

### getModifiedSlopeYVel — constants resolved
The raw memory dump at 0x00723200 resolves:
- constant at 0x00723208 = 0.4 (IEEE-754 double)
- constant at 0x00723210 = 0.1 (IEEE-754 double)
- immediate multiplier = 10.0

Let delta = double[player + 0xa70] - double[player + 0x580] and base = float[player + 0x98c].
- If delta >= 0.1, return base.
- Otherwise scaled = delta * 10.0.
- If scaled <= 0.4, return base * 0.4.
- Otherwise return base * scaled.
This resolves the numerical clamp used by the branch structure. The semantic names of offsets 0xa70, 0x580, and 0x98c remain unknown.

### isFlying — address 0x007253bc
Returns the logical OR of four byte flags at offsets 0x991, 0x992, 0x994, and 0x99c. This confirms a four-flag aggregate predicate; the individual mode names are not mapped by this function alone.

### flipMod — address 0x00723f90
Returns the logical negation of byte flag at offset 0x997. It is a simple state predicate, not a full transition routine.

### addToYVelocity — address 0x00722b10
Loads the double at offset 0x978, adds the input double, then tail-branches to setYVelocity at 0x00722ad0. It therefore routes additive vertical-velocity changes through the same setter/quantization path.

### setYVelocity — address 0x00722ad0
- Converts the input double to a signed integer by truncation toward zero, then converts that integer back to double.
- If the input had a fractional part, it computes the fractional remainder, multiplies by the constant loaded from 0x00722b00, rounds that product to an integer using ARM64 FRINTA, divides by the same constant, and adds the integer part.
- Stores the resulting double at offset 0x978.
The constant at 0x00722b00 was referenced but its bytes were not included in this run's raw-memory ranges. Therefore the exact velocity quantization step is still unresolved; do not hardcode it in Falkana yet.

### playerIsFallingBugged — address 0x00725304
The predicate first checks several state flags at offsets 0x99b, 0xb40, 0x99c, and 0x549. Its remaining branches compare the stored velocity at 0x978 against a value derived from 0x7a8, with sign inversion controlled by flags at 0xa69 and 0x997. This is an exact control-flow observation, but field meanings and the complete semantic condition remain to be mapped.

## Updated next targets
1. Export the constant at 0x00722b00 to determine the exact setYVelocity quantization interval.
2. Export and analyze helper callees used by ringJump and updateJump, including 0x007210ac, 0x006da66c, and remaining updateMove/collision paths.
3. Continue mapping object offsets against class layouts; do not assign guessed field names.
4. Reconstruct collision resolution, slope response, portal transitions, and trigger effects as separate systems, then test them against reference behavior.
