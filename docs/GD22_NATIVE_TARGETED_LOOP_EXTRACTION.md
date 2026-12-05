# Targeted GD 2.2081 loop-function extraction

This follow-up extends the exact-symbol extraction set. It does not repeat the existing
collision-loop analysis and does not claim that the extracted routines have been ported.

## Verified symbol-table boundaries

| Native function | ELF VA | Exact symbol size |
|---|---:|---:|
| `PlayerObject::updateSpecial(float)` | `0x00622b40` | 132 bytes |
| `PlayerObject::updateInternalActions(float)` | `0x00631f4c` | 12 bytes |
| `GJBaseGameLayer::checkCollisions(PlayerObject*,bool,bool)` | `0x00894970` | 3,956 bytes |
| `GJBaseGameLayer::collisionCheckObjects(...)` | `0x0088b734` | 4,132 bytes |

These addresses and sizes are taken from the pinned Geometry Dash 2.2081 ARM64 ELF symbol table.
The extraction workflow now emits each exact symbol-bounded ARM64 disassembly into
`critical-game-loop-disassembly.txt`, alongside the previously captured player and layer update
routines. `updateInternalActions` is already represented by a narrow adapter; re-exporting its
body here is for cross-checking, not a claim of new implementation.

## Porting boundary

- `updateSpecial` is newly registered in the native function manifest, but its state semantics
  and side effects remain unported until its complete body and callees are reviewed.
- `checkCollisions` is an orchestration routine; it must not be replaced by the generic AABB/OBB
  helpers or connected before receiver-specific virtual dispatch is resolved.
- `collisionCheckObjects` was already decomposed in
  `GD22_NATIVE_COLLISION_CHECK_OBJECTS.md`; it is re-exported only to keep a reproducible
  side-by-side reference.
- No production phase callbacks are installed by this change. The 15-phase runtime remains gated.
