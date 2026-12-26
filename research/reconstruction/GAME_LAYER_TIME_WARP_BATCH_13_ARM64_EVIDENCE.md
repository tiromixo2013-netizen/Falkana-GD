# GJBaseGameLayer::updateTimeWarp — Batch 13

## Android ARM64 evidence

Ghidra run 48 successfully decompiled:
- Method: `GJBaseGameLayer::updateTimeWarp(float)`
- Ghidra entry: `0x00954904`
- ELF virtual address: `0x00854904` (Ghidra importer bias +0x100000)
- Body size: 136 bytes.

The lower bound literal is stored at ELF VA `0x0085498C`. Reading the original
ELF bytes gives `0x3DCCCCCD`, float `0.10000000149011612`. The upper bound is
the exact float 2.0.

## Recovered behavior

1. If requested time warp is greater than 2.0, write 2.0 to the base interval
   (+0x330), clear queued time warp (+0x334), and return.
2. Otherwise, if requested time warp is greater than 0.1, write the requested
   value to +0x330 and clear +0x334.
3. If that accepted value is exactly 1.0, invoke the virtual
   `applyTimeWarp(1.0f)` callback (vtable slot +0x590).
4. For values less than or equal to 0.1, write the 0.1 lower bound and clear
   +0x334.

The pure C++ port preserves the strict lower-bound comparison, inclusive
upper-bound behavior, exact-equality callback gate, and raw float literal.
Tests cover values below, at, between and above the bounds, plus the 1.0
callback case.

## Boundary

The callback represents the original virtual `applyTimeWarp` call. This batch
does not reconstruct the body of `applyTimeWarp`, nor does it claim complete
time-warp integration with the Axmol runtime.
