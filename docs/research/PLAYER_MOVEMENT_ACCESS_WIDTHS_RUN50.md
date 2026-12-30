# PlayerObject Movement Access-Width Pass — Android64 Run 50

Source: ARM64 assembly in Actions artifact 18270312944. This classifies direct accesses using x19 as the PlayerObject base. The initial updateMove load through x0 before mov x19,x0 is called out separately.

## Confirmed typed anchors from successful C decompilation

| Offset | Evidence | Safe interpretation |
|---:|---|---|
| +0x9CC | updateTimeMod writes float; updateMove entry loads s8 from [x0,#0x9cc]; updateJump reads 4 bytes | Current player speed / time-mod value (float) |
| +0x798 | updateTimeMod writes 8 bytes; updateMove loads 8 bytes and multiplies into scaled dt | Speed-dependent 8-byte coefficient pair; preserve raw until lanes are identified |
| +0x7A0 | updateTimeMod writes 8 bytes; updateJump reads 8 bytes | Speed-dependent 8-byte coefficient pair |
| +0x7A8 | updateTimeMod writes 8 bytes; updateJump reads 8 bytes | Speed-dependent 8-byte coefficient pair |
| +0x9BC | updateRotation(float,float) immediately returns when nonzero | Rotation-update suppression flag (byte) |
| +0x908 | updateSlopeRotation reads a double and converts slope angle to degrees | Slope-angle value (double) |
| +0x993 | updateTimeMod tests it before ball rotation action; rotation code also checks it | Mode/state flag; exact mode not named from this evidence alone |
| +0xB40 | Rotation overloads and slope routine test it as a flag | Rotation/platformer-related state flag; exact name unconfirmed |

The C output writes speed preset data at +0x798, +0x7A0, and +0x7A8 using 8-byte stores. Do not model these as scalar floats without checking constant data and consumer instructions.

## Access inventory: updateMove

Entry 0x0072b290, 1,306 instructions. R1/W1 = byte read/write, R4/W4 = 4-byte read/write, R8/W8 = 8-byte read/write. Counts are direct accesses using x19 as this-pointer. The entry instruction at 0x0072b2a8 also reads a 4-byte float from [x0,#0x9cc] before x19 is assigned.

| Offset | Accesses | Offset | Accesses |
|---:|---:|---:|---:|
| +0x550 | R8×1 | +0x5E0 | R4×1 |
| +0x668 | R8×1 | +0x67C | R1×1 |
| +0x688 | R4×1 | +0x708 | R1×3 |
| +0x709 | R1×1 | +0x798 | R8×1 |
| +0x878 | R8×5 | +0x880 | R8×4 |
| +0x908 | R8×2 | +0x978 | R8×1 |
| +0x988 | R1×4 | +0x989 | R1×1 |
| +0x990 | R1×3 | +0x991 | R1×4 |
| +0x992 | R1×2 | +0x993 | R1×3 |
| +0x995 | R1×4 | +0x996 | R1×5 |
| +0x99A | R1×2 | +0x99B | R1×1 |
| +0x9B8 | R4×1, W4×6 | +0x9BC | R1×3 |
| +0x9E4 | R1×7 | +0x9F0 | R4×1, W4×2 |
| +0xA00 | R1×1 | +0xA70 | R8×4 |
| +0xAC8 | R8×8, W8×6 | +0xAD0 | R1×1 |
| +0xAD1 | R1×1 | +0xAD2 | R1×1 |
| +0xAE0 | R1×2, W1×3 | +0xAE4 | R4×1, W4×2 |
| +0xAE8 | R1×4, W1×4 | +0xAE9 | R1×1, W1×1 |
| +0xAF0 | R8×2, W8×1 | +0xAF8 | R1×13 |
| +0xB08 | R1×1 | +0xB0C | R4×2 |
| +0xB10 | R8×1 | +0xB28 | R1×3, W1×2 |
| +0xB29 | R1×5 | +0xB2A | R1×9 |
| +0xB2B | R1×3, W1×2 | +0xB40 | R1×2 |
| +0xB64 | R1×1, W1×3 | +0xB98 | R4×1, W4×2 |
| +0xB9C | R4×1, W4×1 | | |

## Access inventory: updateJump

Entry 0x00734c40, 1,056 instructions.

| Offset | Accesses | Offset | Accesses |
|---:|---:|---:|---:|
| +0x5E4 | R1×1 | +0x648 | R1×1 |
| +0x668 | R8×1 | +0x688 | R4×1 |
| +0x708 | R1×1 | +0x798 | R8×2 |
| +0x7A0 | R8×1 | +0x7A8 | R8×1 |
| +0x7C2 | W1×1 | +0x7C3 | W1×1 |
| +0x7C8 | W1×1 | +0x7D8 | W8×1 |
| +0x810 | R8×1, W8×2 | +0x878 | R8×3 |
| +0x880 | R8×2 | +0x888 | R1×2 |
| +0x92A | R1×2, W1×4 | +0x95D | R1×15, W1×1 |
| +0x95E | R1×3, W1×3 | +0x95F | R1×2, W1×1 |
| +0x960 | R1×1, W1×1 | +0x968 | R4×1, W4×1 |
| +0x96C | R4×1, W4×1 | +0x970 | W4×1 |
| +0x974 | R1×8, W1×1 | +0x978 | R8×13, W8×1 |
| +0x988 | R1×4 | +0x989 | R1×2 |
| +0x98C | R4×3 | +0x991 | R1×2 |
| +0x992 | R1×1 | +0x993 | R1×6 |
| +0x994 | R1×1 | +0x995 | R1×11 |
| +0x996 | R1×7 | +0x997 | R1×8 |
| +0x999 | R1×4, W1×3 | +0x99C | R1×2 |
| +0x9BC | R1×2 | +0x9C8 | R4×3 |
| +0x9CC | R4×2 | +0x9E4 | R1×3, W1×6 |
| +0x9E8 | R8×1 | +0x9F4 | R1×3, W1×3 |
| +0xA70 | R8×2 | +0xAC8 | R8×2 |
| +0xAD0 | R1×1 | +0xAD1 | R1×1 |
| +0xAD2 | R1×1 | +0xB0C | R4×4, W4×3 |
| +0xB10 | W8×1 | +0xB28 | R1×1 |
| +0xB29 | R1×1 | +0xB2A | R1×2 |
| +0xB2B | R1×1 | +0xB40 | R1×10 |
| +0xB54 | R4×1 | +0xC18 | R8×7 |
| +0xC34 | W4×2 | | |

## Reconstruction implications

1. updateMove is stateful, not a pure velocity function: it writes +0xAC8 (8-byte value), +0x9B8, +0x9F0, and multiple byte flags in +0xAE0..+0xB64. Mode/state transitions must remain ordered.
2. updateJump writes multiple byte flags and 32/64-bit state values (+0x92A, +0x95E..+0x978, +0x9E4, +0x9F4, +0xB0C, +0xC34). It cannot safely be reduced to setting vertical velocity.
3. Both routines share many byte flags around +0x988..+0x997 and +0xAD0..+0xAD2, plus +0xAC8, +0xB0C, +0xB2A, and +0xB40. These are priority candidates for constructor/reset and mode-toggle cross-references.
4. Keep unknown members as offset-addressed fields in the recovery adapter. Add semantic names only after read/write and lifecycle evidence agrees.

## Next pass

Inspect constructor, reset, mode-toggle, collision, and checkpoint/respawn routines for the shared offsets. Then annotate each updateMove/updateJump basic block with field reads/writes and call side effects. This will allow the Falkana-owned adapter to represent actual GD state transitions rather than a generic movement approximation.
