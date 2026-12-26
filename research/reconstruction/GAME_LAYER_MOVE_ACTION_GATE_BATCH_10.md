# GJBaseGameLayer move-action gate correction — Batch 10

## Reverse-engineering reference

Read-only reference inspected:
- Repository: https://github.com/iArtie/GD-2.2081-Decompiled
- File: `src/Layers/GJBaseGameLayer.cpp`
- Method: `GJBaseGameLayer::processMoveActionsStep(float, bool)`
- Inspected range: lines 4600–4627 at the repository's current main revision.

The function's coordinator order matches Falkana's existing move-action sequence:
1. Mark queued move-command nodes.
2. Process dynamic object actions before transforms.
3. Process transform actions.
4. Process rotation actions.
5. Process dynamic object actions after transforms.
6. Process move actions.
7. Process player-follow actions.
8. Process advanced-follow actions.
9. Process follow actions.
10. Process area actions.
11. Quick-update disabled objects only when the layer is in editor mode and the disabled-object count is positive.

## Independent ARM64 confirmation (Ghidra run 48)

The original Android 2.2081 binary successfully decompiled `GJBaseGameLayer::processMoveActionsStep(float,bool)` at Ghidra `0x0099D1B4` (ELF VA `0x0089D1B4`). The function uses byte `this+0x310C` as the editor-mode gate and signed count `this+0xF2C` as the positive changed-object count before iterating the changed-object array at `this+0xE50` and calling `GameObject::quickUpdatePosition`. This independently confirms the corrected `editorMode && changedObjectCount > 0` condition. The action order in the function body also matches the coordinator order listed above.

## Correction made

Falkana previously gated step 11 on `dualPlayerMode`. The inspected 2.2081 implementation gates it on `m_isEditor`, not dual-player mode. The callback is now named `editorMode`, and the regression test checks that the final quick-update callback runs for editor mode with changed objects and does not run outside editor mode.

No iArtie source code was copied. GitHub reports no declared license for that repository; it is used here only as a read-only reverse-engineering reference.

## Validation

The existing call-order test was updated to cover the corrected gate. Standalone CI must pass before this correction is considered accepted.
