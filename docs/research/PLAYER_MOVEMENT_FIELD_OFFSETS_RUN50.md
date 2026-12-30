# PlayerObject updateMove/updateJump Field-Offset Inventory — Run 50

Source: run 50 Android64 ARM64 disassembly and normalized Ghidra p-code.  
Purpose: raw evidence map for the next typed-state reconstruction pass.

**Important:** offsets below are byte offsets from the PlayerObject base inferred from accesses using the saved `x19` this-pointer register and cross-checked against normalized p-code where possible. Counts are occurrences in the disassembly, not unique semantic fields. They do not establish field names, types, signedness, or whether an access is a read or write. Do not turn this table directly into a C++ struct.

## updateMove

Entry `0x0072b290`, body 5,224 bytes, 1,306 ARM64 instructions.

| Offset | Occurrences |
|---:|---:|
| `+0xAC8` | 14 |
| `+0xAF8` | 13 |
| `+0xB2A` | 9 |
| `+0xAE8` | 8 |
| `+0x9E4` | 7 |
| `+0x9B8` | 7 |
| `+0xB29` | 5 |
| `+0x996` | 5 |
| `+0xB2B` | 5 |
| `+0xB28` | 5 |
| `+0xAE0` | 5 |
| `+0x878` | 5 |
| `+0x995` | 4 |
| `+0x880` | 4 |
| `+0xB64` | 4 |
| `+0x991` | 4 |
| `+0xA70` | 4 |
| `+0x990` | 3 |
| `+0xAF0` | 3 |
| `+0x9F0` | 3 |
| `+0xAE4` | 3 |
| `+0x9BC` | 3 |
| `+0x708` | 3 |
| `+0xB98` | 3 |
| `+0x993` | 3 |
| `+0xAE9` | 2 |
| `+0xB0C` | 2 |
| `+0xB40` | 2 |
| `+0xB9C` | 2 |
| `+0x908` | 2 |
| `+0x992` | 2 |
| `+0x99A` | 2 |
| `+0x798` | 1 |
| `+0x67C` | 1 |
| `+0xAD1` | 1 |
| `+0xAD0` | 1 |
| `+0x550` | 1 |
| `+0xAD2` | 1 |
| `+0x668` | 1 |
| `+0x688` | 1 |
| `+0xB08` | 1 |
| `+0x989` | 1 |
| `+0x709` | 1 |
| `+0x99B` | 1 |
| `+0xB10` | 1 |
| `+0x5E0` | 1 |
| `+0xA00` | 1 |
| `+0x978` | 1 |

The normalized p-code also contains base-plus-offset references at `+0x9CC` and `+0xBE0`; these do not appear as direct `[x19,#imm]` operands in the simple disassembly scan and should be checked in context.

## updateJump

Entry `0x00734c40`, body 4,224 bytes, 1,056 ARM64 instructions.

| Offset | Occurrences |
|---:|---:|
| `+0x95D` | 16 |
| `+0x978` | 14 |
| `+0x995` | 11 |
| `+0xB40` | 10 |
| `+0x9E4` | 9 |
| `+0x974` | 9 |
| `+0x997` | 8 |
| `+0x999` | 7 |
| `+0xB0C` | 7 |
| `+0x996` | 7 |
| `+0xC18` | 7 |
| `+0x95E` | 6 |
| `+0x993` | 6 |
| `+0x9F4` | 6 |
| `+0x92A` | 6 |
| `+0x988` | 4 |
| `+0x9C8` | 3 |
| `+0x878` | 3 |
| `+0x98C` | 3 |
| `+0x95F` | 3 |
| `+0x810` | 3 |
| `+0x96C` | 2 |
| `+0x968` | 2 |
| `+0x9BC` | 2 |
| `+0xC34` | 2 |
| `+0xA70` | 2 |
| `+0x888` | 2 |
| `+0x991` | 2 |
| `+0x989` | 2 |
| `+0x99C` | 2 |
| `+0xB2A` | 2 |
| `+0x960` | 2 |
| `+0x880` | 2 |
| `+0x9CC` | 2 |
| `+0xAC8` | 2 |
| `+0x798` | 2 |
| `+0xAD0` | 1 |
| `+0xAD1` | 1 |
| `+0xAD2` | 1 |
| `+0x970` | 1 |
| `+0x7A8` | 1 |
| `+0xB54` | 1 |
| `+0xB29` | 1 |
| `+0xB2B` | 1 |
| `+0x5E4` | 1 |
| `+0x9E8` | 1 |
| `+0x708` | 1 |
| `+0x648` | 1 |
| `+0x992` | 1 |
| `+0x994` | 1 |
| `+0x688` | 1 |
| `+0x668` | 1 |
| `+0x7C2` | 1 |
| `+0xB10` | 1 |
| `+0x7A0` | 1 |
| `+0xB28` | 1 |
| `+0x7C3` | 1 |
| `+0x7D8` | 1 |
| `+0x7C8` | 1 |

Normalized p-code additionally reports base-plus-offset `+0x4` and `+0x501`; inspect their originating operations before assigning meaning.

## Cross-routine overlap worth resolving first

Both routines touch these offsets (among others): `+0x798`, `+0x878`, `+0x880`, `+0x988`, `+0x989`, `+0x991`, `+0x992`, `+0x993`, `+0x995`, `+0x996`, `+0x9BC`, `+0x9E4`, `+0xA70`, `+0xAC8`, `+0xAD0`, `+0xAD1`, `+0xAD2`, `+0xB0C`, `+0xB28`, `+0xB29`, `+0xB2A`, and `+0xB40`.

Prioritize cross-referencing these with the successful C outputs from run 50 (`updateTimeMod`, both `updateRotation` overloads, `updateShipRotation`, `updateSlopeRotation`) and with other independently recovered PlayerObject methods. Shared offsets may represent mode flags, timers, velocity/state values, or packed fields; names must be earned from instruction-level evidence.

## Required next pass

1. Classify each occurrence as load/store and record access width (byte/halfword/word/doubleword/float).
2. Build basic-block-local def/use chains for high-frequency offsets, especially `+0xAC8`, `+0xAF8`, `+0xB2A`, `+0x95D`, `+0x978`, and `+0x995`.
3. Resolve aliases and bitfields against constructor/init/reset/checkpoint paths before naming fields.
4. Keep the original offset in the Falkana adapter until the semantic mapping is independently confirmed.
