# Geometry Dash 2.2081 ARM64 — updateJump helper recovery (round 2)

This note records machine-level findings from the archived Ghidra disassembly. Addresses below are Ghidra listing VAs; subtract `0x00100000` for the ELF VA. These are behavioral classifications, not recovered C++ source.

## Resolved helper bodies

| Ghidra VA | ELF VA | Bytes | Finding | Confidence |
|---|---:|---:|---|---|
| `0x00720b38` | `0x00620b38` | 100 | Calls `clock_gettime`, converts the returned timespec fields to floating point, and returns a time-like double. Called by `updateJump` immediately before storing the result at PlayerObject+`0x7d8`. | High for clock/time conversion; units/field meaning not yet proven |
| `0x00720f68` | `0x00620f68` | 68 | Decrements a 32-bit reference count at object+`0x10`, using an atomic loop when the global atomic-refcount mode is enabled; invokes the release/deallocation path when the previous count is not positive. | High |
| `0x00e153b8` | `0x00d153b8` | 320 | Generic string construction/copy helper: checks null, calls `strlen`, allocates a length-dependent buffer, copies bytes with `memcpy`, and writes the resulting string object/pointer. It is not a PlayerObject physics routine. | High for string-copy behavior; exact ABI/type remains unknown |

### Why these classifications are grounded

- `FUN_00720b38` calls imported `clock_gettime` at Ghidra VA `0x005d8d60`. It reads the two timespec words, converts them with `scvtf`, divides one by a loaded constant, adds the other, and returns the result. In `updateJump`, the returned double is stored at offset `0x7d8` after a jump-state flag is set and before `incrementJumps()`.
- `FUN_00720f68` loads a global atomic-mode flag, then either uses `ldaxr/stlxr` or a normal load/store to decrement the integer at object+`0x10`. It branches to Ghidra VA `0x00e18ba4` when the count reaches the release condition. In `updateJump`, the caller first compares a temporary object's control-block address against a global sentinel and only calls this helper for the non-sentinel case.
- `FUN_00e153b8` calls `strlen` (`0x005d9080`), computes an allocation size with overflow/page-boundary checks, allocates through `0x00dcd358`, then calls `memcpy` (`0x005d8890`). The `updateJump` callsite prepares a stack string object and a pointer to a constant string, then passes the resulting object to `CCAnimatedSprite::tweenToAnimation`. This supports treating it as a string utility, not gameplay logic.

## Additional native method semantics

### `PlayerObject::setYVelocity` — Ghidra `0x00722ad0`, ELF `0x00622ad0`

- Receives the PlayerObject in `x0` and the candidate velocity in `d0`.
- Converts the value to a signed integer with `fcvtzs`, converts that integer back to double, and compares it with the input.
- If there is a fractional component, it scales that fraction by a constant loaded from `0x00722b00`, rounds with `frinta`, divides by the same constant, and adds the integer part.
- Stores the resulting double at PlayerObject+`0x978`.
- The second integer argument is not used in this 48-byte body. The exact quantization quantum depends on the literal at `0x00722b00`, which must be decoded before reproducing it bit-for-bit.

### `PlayerObject::addToYVelocity` — Ghidra `0x00722b10`, ELF `0x00622b10`

- Loads current Y velocity from PlayerObject+`0x978`, adds the incoming double, then tail-branches to `setYVelocity`.
- Therefore addition inherits the same native quantization and store behavior; it is not a plain unrounded addition.

### `PlayerObject::getModifiedSlopeYVel` — Ghidra `0x00723198`, ELF `0x00623198`

- Computes a horizontal/position delta from PlayerObject+`0xa70` and PlayerObject+`0x580`.
- Applies a threshold and a scaled threshold test; the scaled branch uses a float at PlayerObject+`0x98c`.
- Returns the slope-related result as a float. This is evidence that the field at+`0x98c` participates in slope velocity modification, but its member name and units remain unverified.
- The complete constant pool at `0x00723208` and `0x00723210` still needs decoding before a portable implementation.

### `PlayerObject::flipGravity` — Ghidra `0x0072e7d8`, ELF `0x0062e7d8`

- Changes the gravity-direction byte at PlayerObject+`0x997` only when the requested direction differs.
- Calls `flipMod()`, updates game-layer event state when PlayerObject+`0xc18` is present, clears several state fields, and zeros two double fields at+`0x938` and+`0x930`.
- In one path, halves Y velocity at+`0x978`; other branches call rotation/action and mode-specific routines, including `0x00729c40`, `0x0072683c`, `0x007295b0`, and `0x007245c8`.
- This is a multi-side-effect operation. It must not be represented as merely negating gravity or Y velocity.

### `PlayerObject::spiderTestJump` — Ghidra `0x00734b88`, ELF `0x00634b88`

- Delegates first to `spiderTestJumpInternal(bool)` at Ghidra `0x00733ef4`.
- If a game-layer pointer exists, emits event id `0x12`.
- Calls `0x00726c20` and, based on its result and state bytes at+`0x99b` and+`0x997`, dispatches one of three virtual callbacks through the PlayerObject vtable slot at byte offset `0x158`, using float constants loaded from `0x00734c30`, `0x00734c34`, or `0x00734c38`.
- The internal spider routine remains a separate substantial state machine; this wrapper alone is not a complete spider-jump port.

## Consequences for the Axmol-side reconstruction

1. Do not port `FUN_00e153b8` as game logic; route its effect through a new string/value utility and a native animation-event output.
2. Keep time sampling behind an injectable clock interface. The native function reads system time; deterministic tests should inject a fixed clock rather than call wall-clock time.
3. Treat `0x00720f68` as lifetime management for a temporary reference-counted object, not as a gameplay state transition. The actual destructor/release target at `0x00e18ba4` remains unresolved.
4. Centralize Y-velocity writes through one verified quantizer. Do not implement `addToYVelocity` as an independent raw addition.
5. Keep gravity flip and spider jump as explicit multi-effect branches until every helper, field, and event they touch has a typed shadow-state mapping.
6. No native jump branch is declared ported by this note. The existing `Gd22PlayerMotionPhaseAdapter` still only samples a snapshot, applies an explicit Set/Add velocity command, and reports ground-jump eligibility; it does not execute native `updateJump`.

## Evidence locations

- `full-library/disassembly/part-00033.asm.txt`: `FUN_00720b38`, `FUN_00720f68`.
- `full-library/disassembly/part-00034.asm.txt`: `setYVelocity`, `addToYVelocity`, `getModifiedSlopeYVel`.
- `full-library/disassembly/part-00035.asm.txt`: `flipGravity`.
- `full-library/disassembly/part-00036.asm.txt`: `updateJump`, `spiderTestJump`.
- `full-library/disassembly/part-00206.asm.txt`: `FUN_00e153b8`.
