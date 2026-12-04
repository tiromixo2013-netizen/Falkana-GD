# Geometry Dash 2.2081 ARM64 Physics Inspection — Run 6

Date: 2026-12-04  
Branch: `falkana-core`  
Source: privately retrieved Geometry Dash 2.2081 APK; ARM64 `libcocos2dcpp.so`. The APK itself was not added to the repository.

## Extraction status

GitHub Actions run [#6](https://github.com/tiromixo2013-netizen/Falkana-GD/actions/runs/47234593608) completed successfully. All steps passed: private APK retrieval, ARM64 library extraction, Ghidra setup/analysis, candidate decompilation, artifact packaging, and cleanup.

Artifact: `geometry-dash-2.2081-native-physics-research` (1,496,901 bytes; expires 2026-12-18). It contains Ghidra candidate C output, priority-function output, ELF metadata/symbols, and strings. The output explicitly warns that it is a candidate set, not a complete or verified C++ reconstruction. Most priority functions still fall back to ARM64 disassembly.

## Additional verified observations

- `setYVelocity` at `0x00722ad0`:
  - Converts the incoming double to a signed integer with truncation toward zero.
  - If a fractional remainder exists, loads a double constant from address `0x00722b00`, multiplies the remainder by it, applies `frinta` / AArch64 `FRINTA` (round to nearest, ties away from zero), divides by the same constant, and adds the integer part back.
  - Stores the resulting double at object offset `0x978`.
  - The 8 bytes at `0x00722b00` are `00 00 00 00 00 40 8f 40` (little-endian IEEE-754 double), which decode to **1000.0**. Therefore the fractional remainder is quantized to 0.001 increments using round-to-nearest, ties-away-from-zero (`FRINTA`).

- `resetCollisionLog` at `0x00722ef8`:
  - Clears four collection-like members at offsets `0x598`, `0x5a0`, `0x5a8`, and `0x5b0`.
  - In the non-reset mode it copies two stored integer values at `0x5b8`/`0x5bc` to `0x5c8`/`0x5cc`, then sets four tracking fields `0x5b8` through `0x5c4` to `-1`.
  - In the alternate mode it sets the copied values to `-1` as well.

- `collisionCheckObjects` at `0x0098b734`:
  - Iterates a supplied object-pointer collection using 8-byte entries.
  - Skips entries whose type field at `+0x388` equals 7, or whose byte flags at `+0x28a` / `+0x3ba` are set.
  - Uses a byte lookup table for type values up to `0x2f`; other types take a virtual-call path.
  - Calls a virtual object method for candidate checks. The exact semantic meaning of the lookup table and callback is not established here.

- `updatePlayerScale` at `0x00729c40`:
  - Reads a float from player offset `0x9c8` and passes it to two virtual methods after a helper call.
  - This is evidence of a scale update path, not a complete reconstruction of scale behavior.

- `collidedWithObjectInternal` at `0x0072ea78` was extracted as a substantial candidate (large stack frame and multiple virtual/helper calls), but its full collision response is not yet safely summarized.

## Limits and integration status

This run adds native evidence; it does not produce original C++ source or prove a complete physics implementation. Do not port guessed field names or incomplete decompiler output directly into the Axmol runtime. Preserve unknown offsets/semantics as unresolved until cross-checked against callers, callees, data, and gameplay tests.

No claim is made that the original Geometry Dash game logic is already migrated into Falkana. The current Axmol Android target remains a scaffold while the original game integration path is being established.


## updateJump instruction-level findings (0x00734c40)

The candidate output for updateJump did not decompile into C; it contains ARM64 disassembly fallback. The following are direct instruction-level observations, not semantic field-name guesses:

- The function receives the player object in x0 and preserves it in x19; the incoming scalar argument in s0 is preserved in s11 and later multiplied into a movement/velocity expression.
- It reads input/state bytes at offsets 0xad0, 0xad1, and 0xad2. When both first flags are set, the third flag selects which local input flag remains active.
- It checks bytes at 0xb40 and 0x988 before entering the main path, and reads state at 0x999 to write either 0xd5 or zero to 0x970.
- It reads multiple player fields including 0x7a8, 0x9c8, 0x995, 0x95d, 0x993, 0xb54, and calls helper 0x007253bc (previously identified as isFlying).
- In one branch it calls flipMod (0x00723f90), forms a signed float product using constants loaded from 0x00735cfc/nearby constant pool, converts it to double, then calls addToYVelocity (0x00722b10).
- It subsequently reads stored vertical velocity at 0x978, clamps it against a negative double constant in one branch, and calls setYVelocity (0x00722ad0) with mode/flag argument 5.
- It calls playerIsFallingBugged (0x00725304) more than once and branches on its result; additional helper calls include 0x007252d0 and 0x007255f8.
- The function is long and contains separate branches for different movement states. The available fallback disassembly does not justify assigning all offsets to named gameplay concepts or reconstructing every jump side effect yet.

### What this means for the port

Do not replace PlayerMotionKernel with a simplified formula based on this partial function. The next extraction should resolve the constant pool around 0x00735cfc–0x00735d58, inspect the callees used by the main jump branches, and cross-reference writes to player offsets before implementing the behavior in Axmol.


## Implemented core helper

`Core/Gd22VelocityQuantization.cpp` now reproduces the observed `setYVelocity` arithmetic: truncate the input toward zero, quantize the fractional remainder in 0.001 increments using `std::round` (matching AArch64 FRINTA ties-away-from-zero), then add the integer part. A dedicated CTest target covers positive/negative values, exact half steps, integral values, and carry across integer boundaries. This helper is isolated and is not yet wired into the placeholder player-motion runtime; integration awaits a verified mapping of the original call sites and state transitions.


## Helper semantics recovered from updateJump callees

The same priority disassembly contains complete instruction sequences for three small helpers called by updateJump:

- flipMod (0x00723f90) returns the logical inverse of the byte at player offset 0x997. It loads that byte and returns 1 when it is zero, otherwise 0.
- isFlying (0x007253bc) returns true when any of the bytes at offsets 0x991, 0x992, 0x994, or 0x99c is nonzero; otherwise it returns false. This is an exact OR of four flags, not a mode enum.
- playerIsFallingBugged (0x00725304) first checks bytes 0x99b, 0xb40, 0x99c, and 0x549. If any is set, it delegates to helper 0x007252d0 with twice the value at 0x7a8 converted to float; the delegated comparison is not reconstructed in this artifact. Otherwise it compares the double at 0x978 against a gravity-derived threshold using bytes 0xa69 and 0x997 to select sign/comparison direction. The exact comparison instructions are visible, but the meaning of those flags remains unnamed.

These helper observations narrow the updateJump control flow, but do not resolve its constant-pool values or all of its movement-state branches. In particular, the 0x007252d0 callee still needs its own disassembly before the falling predicate can be ported faithfully.


## updateJump constant-pool decode (Run 6 raw bytes)

The exported raw bytes at Ghidra image address 0x00735cfc were decoded as little-endian IEEE-754 float32 values. These are data values only; their gameplay meanings are not assigned unless a direct load/use sequence supports it.

| Address | float32 | Evidence / use |
|---|---:|---|
| 0x00735cfc | 0.9581990242 | Loaded by updateJump into s10 at 0x00734d10; later multiplied by its incoming scalar and other mode factors. |
| 0x00735d00 | 0.8 | Loaded as a secondary scale factor at 0x00734d3c. |
| 0x00735d04 | 0.6 | Loaded by updateJump at 0x00734d58. |
| 0x00735d08 | 0.9 | Present in the pool; no semantic assignment here. |
| 0x00735d0c | 9999.0 | Present in the pool; no semantic assignment here. |
| 0x00735d10 | -7.52941179 | Present in the pool; no semantic assignment here. |
| 0x00735d14 | 9.41176414 | Present in the pool; no semantic assignment here. |
| 0x00735d18 | 0.85 | Present in the pool; no semantic assignment here. |
| 0x00735d1c | 1.2 | Present in the pool; no semantic assignment here. |
| 0x00735d20 | 0.4 | Present in the pool; no semantic assignment here. |
| 0x00735d24 | 57.29578018 | Present in the pool; likely degree/radian conversion by numeric value, but not assigned to a gameplay branch without a matching use. |
| 0x00735d28 | 80.0 | Present in the pool; no semantic assignment here. |
| 0x00735d2c | 40.0 | Present in the pool; no semantic assignment here. |
| 0x00735d30 | 4.65661287e-10 | Loaded at 0x00734cd4 and multiplied before the 1000.0 factor at 0x00734ce4; full unit/meaning unresolved. |
| 0x00735d34 | 1000.0 | Loaded at 0x00734ce4 in the integer/state calculation near 0x00734cec. |
| 0x00735d38 | 0.3 | Present in the pool; no semantic assignment here. |
| 0x00735d40 | 2.0 | Present in the pool. |
| 0x00735d44 | 1.775 | Present in the pool. |
| 0x00735d48 | 0.1 | Loaded later in updateJump at 0x00734f10. |
| 0x00735d40 | 2.0 | Present in the pool. |
| 0x00735d44 | 1.775 | Present in the pool. |
| 0x00735d48 | 0.1 | Loaded later in updateJump at 0x00734f10. |
| 0x00735d50 | -2.0 | Loaded at 0x00734de8 and compared against the delta at 0x00734dec. |
| 0x00735d54 | 1.32499993 | Present in the pool. |
| 0x00735d58 | -6.4 | Loaded at 0x00734f3c and divided by the selected scale at 0x00734f4c. |
| 0x00735d60 | 1.399999976 (float64) | Loaded as a double at 0x00735004; the full 8-byte value decodes to approximately 1.4. |


The float decode confirms several constants used by updateJump, but it does not reconstruct the routine's full state machine. In particular, the helper at 0x007252d0 is still an explicit blocker: a new extraction run now exports its instruction range and raw bytes directly before any port is attempted.
