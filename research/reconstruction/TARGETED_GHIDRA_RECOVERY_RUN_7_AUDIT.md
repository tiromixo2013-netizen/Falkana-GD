# Targeted Ghidra Recovery Run 7 — Android ARM64 Audit

Date: 2026-12-26  
Repository branch: `toolchain/reverse-engineering-lab`  
Workflow run: [52007112218](https://github.com/tiromixo2013-netizen/Falkana-GD/actions/runs/52007112218)  
Input library: verified Android64 `libcocos2dcpp.so` from full-analysis run 48.

## Result

The targeted recovery workflow completed successfully and uploaded artifact
`falkana-targeted-ghidra-recovery-52007112218` (artifact ID `17935770768`).

It processed 12 functions:

- **2 emitted decompiler C:** `GJBaseGameLayer::collisionCheckObjects` and
  `GJBaseGameLayer::checkCollisions`.
- **10 emitted normalized P-code plus ARM64 assembly/xrefs/variable reports:**
  `PlayerObject::updateMove`, `updateJump`, `ringJump`,
  `spiderTestJumpY`, `spiderTestJumpX`, `startDashing`,
  `playSpiderDashEffect`, `flipGravity`, `GJBaseGameLayer::teleportPlayer`,
  and `toggleDualMode`.

The ten P-code-only results are **not** complete C++ implementations and must
undergo instruction/semantic reconstruction. The two C outputs are Ghidra
pseudocode with raw offsets and recovered calls, not drop-in compilable source.

## Newly confirmed collision pipeline details

From `0x0098b734_collisionCheckObjects_decompile.c`:

1. The player rectangle is fetched before iterating candidates.
2. Object type 7 and byte flags at GameObject offsets `+0x28A` and `+0x3BA`
   are rejected before type dispatch.
3. Types 0 and `0x15` enter the primary deferred vector at layer offsets
   `+0x3200` / count `+0x31F4`.
4. Types 2 and `0x2F` enter the independent secondary vector at
   `+0x3220` / count `+0x3218`.
5. Other candidates call vtable slot `+0x5F8` (eligibility), select their
   rectangle through `+0x520`, except type `0x19` which requests the special
   rectangle through `+0x528` with arguments 2 and 2.
6. The circle path is selected by GameObject float `+0x374 > 0` and calls
   `playerCircleCollision`; otherwise inclusive rectangle edge comparisons
   are used.
7. Rotated candidates are gated by byte `+0x2E8` and the layer setting at
   `+0x1B7`; both one-way OBB overlap tests must pass. The player OBB is
   refreshed through vtable slot `+0x610` in this branch.
8. After geometry, `canTouchObject` runs, followed by the immediate object-type
   side-effect switch. This is important: the existing C++ candidate collector
   models the filtering/geometry stages, while `describeCollisionObjectDispatch`
   is metadata and does not yet execute the original side effects.

From `0x00994970_checkCollisions_decompile.c`:

1. Both queue counts are reset at function entry.
2. The primary deferred queue is traversed in reverse insertion order.
   Group-disabled objects are skipped; moving-object testing is conditional;
   cached player/object rectangles are compared; after each resolved object,
   player bounds are refreshed.
3. The placed checkpoint removal check occurs after the primary queue pass.
4. Player bounds are refreshed and vtable slot `+0x610` is called before
   scanning the secondary queue.
5. The secondary queue is traversed in forward insertion order. It uses
   circle-vs-rectangle handling and the same two-way OBB test for rotated
   objects.
6. A matching secondary object returns through the layer callback path (unless
   the boolean mode parameter selects the alternate return); otherwise
   `PlayerObject::postCollision` is called after the scan.

These findings corroborate and sharpen the existing Batch16–18 C++ queue
adapters. They also identify the next major missing port: the **actual
immediate object-type side-effect dispatcher** in `collisionCheckObjects`.
The metadata table in Batch20 must not be mistaken for that dispatcher.

## Next implementation order

1. Compare the new decompiler C against the existing
   `CollisionCandidatePipeline`, `CollisionDeferredObjectPass`, and
   `CollisionSecondaryObjectPass`; correct only evidence-backed discrepancies.
2. Port the immediate object-type switch as callback-driven C++ behavior,
   preserving the recovered branch order and object-specific guards.
3. Reconstruct the ten P-code-only routines, prioritizing
   `updateMove` and `updateJump`, without substituting guessed formulas.
4. Add focused tests for each newly ported branch before wiring it into the
   Android/Axm​​ol runtime.

## Artifact

GitHub Actions artifact:
`falkana-targeted-ghidra-recovery-52007112218`

The artifact contains the two decompiler C files, ten normalized P-code files,
ARM64 assembly, xrefs, and before/after variable reports. It expires 2027-01-25.
