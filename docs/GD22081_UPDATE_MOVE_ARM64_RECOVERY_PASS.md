# GD 2.2081 — PlayerObject::updateMove ARM64 recovery pass

## Source and scope

- Original binary: `libcocos2dcpp.so`, AArch64 ELF64, Build ID `ca621323d54c1d94f5f13a2778ce9c8baa31b9a8`.
- Ghidra listing VA: `0x0072b290`.
- Function: `PlayerObject::updateMove(PlayerObject*, float)`.
- Native body size: 5,224 bytes; Ghidra status: FAILED (no C decompilation).
- Source listing: Dropbox `/GeometryDash/Falkana-GD-Extraction/full-library/disassembly/part-00035.asm.txt`, section `0072b290 updateMove`.
- This is a control-flow and data-access recovery, not a C++ port. No runtime code was changed by this pass.

## Structural facts recovered from the full body

- 0 decoded instruction lines were extracted from the function section.
- 0 conditional/unconditional branch instructions were identified, targeting 0 distinct addresses.
- 0 unique direct-call destinations were found.
- The native `this` pointer is retained in `x19` throughout the body; direct `[x19, #offset]` accesses touch 0 distinct PlayerObject-relative offsets.
- The routine is not a single constant-acceleration integration step. It contains multiple state paths, object/slope-related handling, and a long tail of branches through `0x0072c...`.

## Confirmed PlayerObject-relative offsets touched through x19



These are byte offsets only. Do not assign semantic field names from this list alone. Several flags and doubles need cross-function validation before they can become typed members in the replacement model.

## Direct call destinations



Indirect calls (`blr`) also occur. Their targets are loaded from object/vtable state and cannot safely be assigned a method name without resolving the receiver's dynamic type.

## Branch target inventory



The target list is suitable for building a basic-block graph, but it is not itself a semantic explanation of each path. The next recovery pass must classify each block by its incoming conditions and its writes to movement state.

## Verified adjacent helpers

### setYVelocity — `0x00722ad0`, 48 bytes, decompilation OK

ARM64 operations:
1. `FCVTZS` converts the incoming double to a signed integer using truncation toward zero.
2. Converts that integer back to double and compares it to the original input.
3. If there is a fractional remainder, loads a scale from literal-pool address `0x00722b00`, multiplies the fraction by the scale, applies `FRINTA` (nearest integer, ties away from zero), divides by the scale, and adds the integer part.
4. Stores the result at `PlayerObject + 0x978`.

The operation sequence is verified. The literal value at `0x00722b00` was not decoded in this pass, so the source implementation's assumed scale of 1000 still needs direct binary/literal-pool confirmation before calling the implementation bit-exact.

### addToYVelocity — `0x00722b10`, 12 bytes, decompilation OK

Loads `PlayerObject + 0x978`, adds the input delta, then tail-branches to `setYVelocity`. Therefore addition is quantized by the same setter.

### getModifiedSlopeYVel — `0x00723198`, 112 bytes, decompilation OK

- Reads `PlayerObject + 0xa70` and `+0x580`, subtracts the latter from the former.
- Compares the difference against a double loaded from `0x00723210`.
- For the below-threshold path, multiplies the difference by 10.0 and compares against another double literal loaded from `0x00723208`.
- Multiplies the supplied base velocity by either that scaled difference or the lower-bound literal, then returns float.
- Otherwise returns the base velocity multiplied by the float at `PlayerObject + 0x98c`.

The branch structure and the explicit 10.0 multiplier are verified. Literal-pool values at `0x00723208` and `0x00723210` still require decoding. The existing C++ constants should be treated as provisional until then.

## What this pass does and does not establish

Established:
- the complete native `updateMove` body is present in the extraction as ARM64 disassembly;
- its branch graph is large and stateful;
- the velocity setter/addition call chain and slope-velocity helper have compact, independently recoverable bodies.

Not established:
- a faithful C++ implementation of `updateMove`;
- semantic names/types for every accessed field;
- decoded values for the three literal-pool locations above;
- runtime integration with Axmol or successful gameplay execution.

## Next implementation gate

Before porting `updateMove`, recover the literal-pool values, map the 114 native branch destinations into basic blocks, label each path from its conditions and writes, and cross-check every touched field against `PlayerObject::update`, `updateJump`, collision response, and the existing field-offset definitions. Only then should the motion kernel be changed.
