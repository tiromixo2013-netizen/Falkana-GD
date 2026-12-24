# GD 2.2081 — PlayerObject::updateMove ARM64 recovery pass

## Source and scope

- Original binary: `libcocos2dcpp.so`, AArch64 ELF64, Build ID `ca621323d54c1d94f5f13a2778ce9c8baa31b9a8`.
- Ghidra listing VA: `0x0072b290`.
- Function: `PlayerObject::updateMove(PlayerObject*, float)`.
- Native body size: 5,224 bytes; Ghidra status: FAILED (no C decompilation).
- Source listing: Dropbox `/GeometryDash/Falkana-GD-Extraction/full-library/disassembly/part-00035.asm.txt`, section `0072b290 updateMove`.
- This is a control-flow and data-access recovery, not a C++ port. No runtime code was changed by this pass.

## Structural facts recovered from the full body

- 1306 decoded instruction lines were extracted from the function section.
- 337 branch instructions were identified, targeting 213 distinct addresses.
- 19 unique direct-call destinations were found.
- The native `this` pointer is retained in `x19`; direct `[x19, #offset]` accesses touch 49 distinct PlayerObject-relative offsets.
- The routine is not a single constant-acceleration integration step. It contains multiple state paths, object/slope-related handling, and a long tail of branches through `0x0072c...`.

## Confirmed PlayerObject-relative offsets touched through x19

- `0x550`
- `0x5e0`
- `0x668`
- `0x67c`
- `0x688`
- `0x708`
- `0x709`
- `0x798`
- `0x878`
- `0x880`
- `0x908`
- `0x978`
- `0x988`
- `0x989`
- `0x990`
- `0x991`
- `0x992`
- `0x993`
- `0x995`
- `0x996`
- `0x99a`
- `0x99b`
- `0x9b8`
- `0x9bc`
- `0x9e4`
- `0x9f0`
- `0xa00`
- `0xa70`
- `0xac8`
- `0xad0`
- `0xad1`
- `0xad2`
- `0xae0`
- `0xae4`
- `0xae8`
- `0xae9`
- `0xaf0`
- `0xaf8`
- `0xb08`
- `0xb0c`
- `0xb10`
- `0xb28`
- `0xb29`
- `0xb2a`
- `0xb2b`
- `0xb40`
- `0xb64`
- `0xb98`
- `0xb9c`

These are byte offsets only. Do not assign semantic field names from this list alone. Several flags and doubles need cross-function validation before they can become typed members in the replacement model.

## Cross-check against the current original-object field map

Nine of the 49 accessed offsets already have named entries in `EngineAdapter/Gd22081PlayerObjectFieldOffsets.h`:

| Offset | Existing field-map name |
|---|---|
| `+0x978` | `YVelocity` |
| `+0x991` | `IsShip` |
| `+0x992` | `IsBird` |
| `+0x993` | `ModeFlag993` |
| `+0x996` | `ModeFlag996` |
| `+0x99b` | `FallingFlag99b` |
| `+0x99c` | `FallingFlag99c` |
| `+0xa70` | `CurrentHeight` |
| `+0xb40` | `FallingFlagB40` |

The remaining 40 offsets are not named by the current field map. This is a concrete integration gap: do not extend the enum with guessed names or types merely to make the movement routine compile.

## Native calls grouped by role

The direct calls include the following symbol-resolved routines:

- Movement/state behavior: `playDynamicSpiderRun`, `isInNormalMode`, `flipMod`, `doReversePlayer`, `exitPlatformerAnimateJump`.
- Animation/rotation behavior: `tweenToAnimation`, `runAnimation`, `runRotateAction`, `convertToClosestRotation`, `updateRotation`.
- Numeric helpers: `cosf`, `clampf`, `rand`.
- Non-gameplay/compiler support observed in the same routine: `memcmp`, `operator.delete`, `FUN_00e153b8`, `FUN_00e18d28`, and `FUN_00720f68`. These are not to be mistaken for movement algorithms.

There are also indirect virtual calls. Their targets must be resolved against the actual receiver/vtable path before a source-level method can be assigned.

## Direct call destinations

- `0x005d8860 — cosf`
- `0x005d9150 — __stack_chk_fail`
- `0x005d97a0 — rand`
- `0x005d9b10 — memcmp`
- `0x006712e0 — runAnimation`
- `0x00671608 — tweenToAnimation`
- `0x00720f68 — FUN_00720f68`
- `0x00722d14 — exitPlatformerAnimateJump`
- `0x00723f90 — flipMod`
- `0x007253e0 — convertToClosestRotation`
- `0x007255f8 — runRotateAction`
- `0x00725a28 — updateRotation`
- `0x00726638 — isInNormalMode`
- `0x0072a2c4 — doReversePlayer`
- `0x0072adf8 — playDynamicSpiderRun`
- `0x00c1f0cc — clampf`
- `0x00e153b8 — FUN_00e153b8`
- `0x00e18ba4 — operator.delete`
- `0x00e18d28 — FUN_00e18d28`

Indirect calls (`blr`) also occur. Their targets are loaded from object/vtable state and cannot safely be assigned a method name without resolving the receiver's dynamic type.

## Branch target inventory

- `0x0072b2f0`
- `0x0072b304`
- `0x0072b318`
- `0x0072b324`
- `0x0072b328`
- `0x0072b354`
- `0x0072b388`
- `0x0072b398`
- `0x0072b3a4`
- `0x0072b3ac`
- `0x0072b3b8`
- `0x0072b3c4`
- `0x0072b3c8`
- `0x0072b3d0`
- `0x0072b3e0`
- `0x0072b3f8`
- `0x0072b424`
- `0x0072b440`
- `0x0072b464`
- `0x0072b46c`
- `0x0072b474`
- `0x0072b47c`
- `0x0072b4a0`
- `0x0072b544`
- `0x0072b554`
- `0x0072b568`
- `0x0072b5b4`
- `0x0072b5bc`
- `0x0072b5c0`
- `0x0072b5c8`
- `0x0072b5dc`
- `0x0072b5f4`
- `0x0072b5f8`
- `0x0072b600`
- `0x0072b610`
- `0x0072b61c`
- `0x0072b668`
- `0x0072b680`
- `0x0072b690`
- `0x0072b6a0`
- `0x0072b6b0`
- `0x0072b6b8`
- `0x0072b6c0`
- `0x0072b6d8`
- `0x0072b6fc`
- `0x0072b72c`
- `0x0072b734`
- `0x0072b738`
- `0x0072b74c`
- `0x0072b778`
- `0x0072b798`
- `0x0072b7a0`
- `0x0072b7a4`
- `0x0072b7cc`
- `0x0072b7f0`
- `0x0072b81c`
- `0x0072b840`
- `0x0072b850`
- `0x0072b890`
- `0x0072b8b8`
- `0x0072b8cc`
- `0x0072b908`
- `0x0072b918`
- `0x0072b948`
- `0x0072b950`
- `0x0072b96c`
- `0x0072b988`
- `0x0072b998`
- `0x0072b9bc`
- `0x0072b9d8`
- `0x0072ba10`
- `0x0072ba2c`
- `0x0072ba40`
- `0x0072ba64`
- `0x0072ba74`
- `0x0072ba90`
- `0x0072ba94`
- `0x0072bac0`
- `0x0072bad0`
- `0x0072baf0`
- `0x0072bb10`
- `0x0072bb54`
- `0x0072bb70`
- `0x0072bb98`
- `0x0072bba0`
- `0x0072bbac`
- `0x0072bbc4`
- `0x0072bc0c`
- `0x0072bc1c`
- `0x0072bc2c`
- `0x0072bc3c`
- `0x0072bc4c`
- `0x0072bc58`
- `0x0072bc60`
- `0x0072bc80`
- `0x0072bc88`
- `0x0072bcb0`
- `0x0072bcb8`
- `0x0072bcd8`
- `0x0072bce0`
- `0x0072bcf8`
- `0x0072bd08`
- `0x0072bd1c`
- `0x0072bd2c`
- `0x0072bd5c`
- `0x0072bdec`
- `0x0072bdfc`
- `0x0072be10`
- `0x0072be14`
- `0x0072be24`
- `0x0072beac`
- `0x0072beb8`
- `0x0072bec0`
- `0x0072bf24`
- `0x0072bf28`
- `0x0072bf38`
- `0x0072bf4c`
- `0x0072bf68`
- `0x0072bf78`
- `0x0072bf9c`
- `0x0072bfa8`
- `0x0072bfb8`
- `0x0072bfc4`
- `0x0072bfd4`
- `0x0072bfe0`
- `0x0072bfec`
- `0x0072c000`
- `0x0072c004`
- `0x0072c010`
- `0x0072c020`
- `0x0072c024`
- `0x0072c02c`
- `0x0072c040`
- `0x0072c060`
- `0x0072c068`
- `0x0072c070`
- `0x0072c088`
- `0x0072c094`
- `0x0072c0a0`
- `0x0072c12c`
- `0x0072c140`
- `0x0072c150`
- `0x0072c158`
- `0x0072c15c`
- `0x0072c168`
- `0x0072c1f4`
- `0x0072c208`
- `0x0072c218`
- `0x0072c220`
- `0x0072c23c`
- `0x0072c24c`
- `0x0072c258`
- `0x0072c268`
- `0x0072c278`
- `0x0072c28c`
- `0x0072c29c`
- `0x0072c2ac`
- `0x0072c2c0`
- `0x0072c2c8`
- `0x0072c2d4`
- `0x0072c2e8`
- `0x0072c2f8`
- `0x0072c308`
- `0x0072c320`
- `0x0072c330`
- `0x0072c340`
- `0x0072c358`
- `0x0072c368`
- `0x0072c378`
- `0x0072c388`
- `0x0072c398`
- `0x0072c3ac`
- `0x0072c3b8`
- `0x0072c3c0`
- `0x0072c418`
- `0x0072c428`
- `0x0072c43c`
- `0x0072c48c`
- `0x0072c49c`
- `0x0072c4b0`
- `0x0072c4f4`
- `0x0072c500`
- `0x0072c508`
- `0x0072c51c`
- `0x0072c52c`
- `0x0072c53c`
- `0x0072c550`
- `0x0072c560`
- `0x0072c570`
- `0x0072c584`
- `0x0072c594`
- `0x0072c5a4`
- `0x0072c5b4`
- `0x0072c5c4`
- `0x0072c5d4`
- `0x0072c5e4`
- `0x0072c5f4`
- `0x0072c604`
- `0x0072c614`
- `0x0072c624`
- `0x0072c634`
- `0x0072c644`
- `0x0072c654`
- `0x0072c674`
- `0x0072c680`
- `0x0072c68c`
- `0x0072c69c`
- `0x0072c6ac`
- `0x0072c6bc`
- `0x0072c6cc`
- `0x0072c6dc`
- `0x0072c6ec`
- `0x0072c808`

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

Before porting `updateMove`, recover the literal-pool values, map the native branch destinations into basic blocks, label each path from its conditions and writes, and cross-check every touched field against `PlayerObject::update`, `updateJump`, collision response, and the existing field-offset definitions. Only then should the motion kernel be changed.
