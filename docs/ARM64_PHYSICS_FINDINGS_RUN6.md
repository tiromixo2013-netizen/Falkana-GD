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
  - If a fractional remainder exists, loads a double constant from address `0x00722b00`, multiplies the remainder by it, applies `frinta` (round to integral, ties to even), divides by the same constant, and adds the integer part back.
  - Stores the resulting double at object offset `0x978`.
  - The 8 bytes at `0x00722b00` are `00 00 00 00 00 40 8f 40` (little-endian IEEE-754 double), which decode to **1000.0**. Therefore the fractional remainder is quantized to 0.001 increments using round-to-nearest, ties-to-even (`frinta`).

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
