# Geometry Dash 2.2081 ARM64 Player Physics Findings

## Evidence source

Research artifact from workflow run 47455357276, based on the user-provided original APK whose SHA-256 was verified as:

`51a49f68c7b241031ee66c00121d9c2f8feb74ac583f12d4b5006c47b31947b0`.

The Ghidra export is candidate-level reverse engineering, not a complete source reconstruction. Ghidra addresses in the report are 0x100000 above the ELF virtual addresses. No proprietary shared-library bytes are included in the artifact.

## Confirmed low-level behavior

### Y-velocity quantization

- `PlayerObject::setYVelocity`: Ghidra VA `0x00722ad0`, ELF VA `0x00622ad0`.
- Stores the resulting double at `PlayerObject + 0x978`.
- ARM64 sequence: convert to signed integer with truncation toward zero; if a fractional remainder exists, multiply it by the constant at Ghidra VA `0x00722b00`, execute `FRINTA`, divide by the same constant, then add the integer part.
- The constant is consistent with 1000.0 in the existing Falkana quantization helper. AArch64 `FRINTA` means nearest integer with ties away from zero. Do not describe this as ties-to-even.
- `PlayerObject::addToYVelocity`: Ghidra VA `0x00722b10`, ELF VA `0x00622b10`; adds to the value at offset `0x978` and tail-branches to setYVelocity, so it shares the same quantization.

### Gravity direction and falling predicate

- `PlayerObject::flipMod`: Ghidra VA `0x00723f90`, ELF VA `0x00623f90`; reads byte flag at offset `0x997` and returns +1 when clear, -1 when set.
- `PlayerObject::playerIsFallingBugged`: Ghidra VA `0x00725304`, ELF VA `0x00625304`.
- The simple branch reads gravity at `+0x7a8`, velocity at `+0x978`, upside-down flag at `+0xa69`, and gravity-direction flag at `+0x997`. It uses a doubled-gravity threshold and reverses the comparison according to the gravity-direction flag.
- When any of flags at `+0x99b`, `+0xb40`, `+0x99c`, or `+0x549` is set, it delegates to helper Ghidra VA `0x007252d0` (ELF VA `0x006252d0`). That helper is therefore part of the behavior and must not be omitted from a port.

### Slope vertical-velocity modifier

- `PlayerObject::getModifiedSlopeYVel`: Ghidra VA `0x00723198`, ELF VA `0x00623198`.
- Reads doubles at offsets `+0xa70` and `+0x580`, and a float at `+0x98c`.
- If the difference is at or above a constant threshold at Ghidra VA `0x00723210`, it returns the base float unchanged. Otherwise it scales the base value by the difference multiplied by 10, capped by a second constant at `0x00723208`.
- The raw constant pool confirms the threshold is approximately 0.1 and the minimum multiplier approximately 0.4 (float-precision values stored as doubles). For differences below 0.1, the multiplier is max(0.4, difference * 10); at or above 0.1, the base slope velocity is returned unchanged. The semantic field names still require cross-validation; do not bake guessed names into production physics.

### Collision candidate processing

- `GJBaseGameLayer::collisionCheckObjects`: Ghidra VA `0x0098b734`, ELF VA `0x0088b734`.
- It derives the player's bounding rectangle, iterates the supplied object vector, skips selected object types/flags, and handles types 0 and 0x15 through a separate per-frame vector path.
- Other candidates pass virtual collision filtering, rectangle intersection or circle collision, optional OBB overlap checks, then `canTouchObject` before the object-type response switch.
- This proves collision handling is coupled to GameObject virtual methods, player bounds, layer state and mutable per-frame vectors. A flat AABB-only replacement is not parity.

### Mode-specific spider path

- `PlayerObject::spiderTestJumpInternal(bool)`: Ghidra VA `0x00733ef4`, ELF VA `0x00633ef4`.
- The decompilation uses PlayerObject flags, GameLayer portal limits, virtual node bounds/positions, CCRect, arrays and collision/object data. It is not a self-contained jump formula; it depends on Cocos object layout and runtime state.

## Critical unresolved routines

Ghidra could not normalize several central functions because of conflicting symbol/type-size information:
- `ringJump` — Ghidra `0x0073bc08`, ELF `0x0063bc08`.
- `updateJump` — Ghidra `0x00734c40`, ELF `0x00634c40`.
- `flipGravity` — Ghidra `0x0072e7d8`, ELF `0x0062e7d8`.
- `updateMove` — Ghidra `0x0072b290`, ELF `0x0062b290`.

The artifact preserves ARM64 instruction listings for these priority candidates. Do not treat a failed decompilation as proof the behavior is unavailable; it means the current Ghidra type model needs repair. The next reverse-engineering pass should correct function signatures/structure typing and export instruction ranges by ELF virtual address, rather than relying on symbol-name matching in objdump.

## Falkana integration consequences

1. Keep `PlayerMotionKernel` marked as a prototype. Do not connect it as authoritative physics yet.
2. Build an Android ARM64 ABI/state adapter around verified field offsets only after class construction, object lifetime, vtable and ownership dependencies are understood.
3. Port small, isolated helpers first (velocity quantization and validated scalar predicates), with unit tests against the recovered instruction behavior.
4. Collision and mode transitions require the coupled GameObject/GJBaseGameLayer semantics, not only PlayerObject equations.
5. Preserve the original level/object data and gameplay semantics while Axmol owns the replacement Vulkan renderer. Do not load the original monolithic Cocos/GLES library beside Axmol and call arbitrary methods through guessed pointers.

## Build artifact status

Workflow run 47454697708 completed successfully and produced:
- Vulkan ARM64 parallel-preprocessing debug APK (SHA-256 `69d06f2547b2edacbc5a6db121ce055ffc603dd5e16e9bd426bbfe3851acf8b9`).
- Vulkan ARM64 serial-preprocessing debug APK (SHA-256 `ae817372fdd37b0295285d394d2ba561d50bd48c6f0aa87ff0081e8adaf93604`).

Both APK ZIP archives passed integrity checks and contain `lib/arm64-v8a/libFalkana.so` and compiled Axmol shaders. They do not yet contain the original Geometry Dash asset set or a complete playable game. They are engine integration test builds, not a completed game replacement. Device Vulkan startup and gameplay have not been verified.


## Exact collision candidate gate port (2026-12-21)

The full Ghidra pass in workflow `50921834686` successfully normalized
`GJBaseGameLayer::collisionCheckObjects` at ELF VA `0x0088b734`. The
pre-response gate is now represented by `Gd22CollisionCandidateFilter` in
Core and covered by `gd22_collision_candidate_filter_tests`.

The typed input preserves the recovered order:
1. Skip object type 7, then skip `GameObject +0x28a` and `+0x3ba` flags.
2. Defer types 0 and `0x15` to the separate per-frame vector path.
3. Apply the `hasBeenActivatedByPlayer` virtual gate.
4. For non-positive radius, test the object rect; type `0x19` uses the adjusted
   rect returned by virtual slot `+0x528` with scale arguments 2.0/2.0.
5. For positive radius, require the result of the original
   `playerCircleCollision` operation; the adapter does not substitute an AABB.
6. Apply two-way OBB overlap only when the object's OBB flag is set and the
   original layer/radius condition permits it.
7. Apply `canTouchObject` last.

This is only the candidate gate. It does not implement the subsequent
object-type response switch, player mode changes, trigger effects, collision
response, or mutable layer vectors. OBB input must be built from valid finite
original object geometry; the existing finite-coordinate OBB translation does
not claim NaN parity.
