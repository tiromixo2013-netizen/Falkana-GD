# Player movement and jump instruction-level notes

Source: original Geometry Dash 2.2081 ARM64 library, extracted from APK analysis artifact 17808611257.
The Ghidra importer maps the ELF address space with a +0x100000 bias. Therefore, subtract 0x100000 from addresses printed in Ghidra inventory/disassembly to obtain the ELF link-time virtual address. This was cross-checked against ELF function symbols and llvm-objdump output.

## Verified entry points

| Routine | ELF VA | Ghidra mapped address | ELF symbol size | Ghidra function body |
|---|---:|---:|---:|---:|
| PlayerObject::updateMove(float) | 0x0062B290 | 0x0072B290 | 5,512 bytes | 5,224 bytes |
| PlayerObject::updateJump(float) | 0x00634C40 | 0x00734C40 | 4,284 bytes | 4,224 bytes |
| GJBaseGameLayer::update(float) | 0x0089D808 | 0x0099D808 | see ELF symbol table | decompiled C available |

Raw instruction files are in the same artifact under:
- Ghidra-Decompilation/libcocos2dcpp/disassembly/0x72b290_updateMove.asm.txt
- Ghidra-Decompilation/libcocos2dcpp/disassembly/0x734c40_updateJump.asm.txt

## updateMove: confirmed data flow and helper calls

The entry code reads:
- this + 0x9cc as a float, then converts it to double.
- this + 0x798 as a double.
- Multiplies those values to form the scaled time value used throughout the routine.
- this + 0xac8 as a double horizontal-velocity/state value.
- Several mode/state bytes including offsets 0x988, 0x67c, 0xaf8, 0xad0, 0xad1, 0xad2 and 0x9e4.

The instruction stream calls these already decompiled helpers (Ghidra addresses shown):
- 0x72adf8 PlayerObject::playDynamicSpiderRun
- 0x726638 PlayerObject::isInNormalMode
- 0x723f90 PlayerObject::flipMod
- 0x722d14 PlayerObject::exitPlatformerAnimateJump
- 0x7255f8 PlayerObject::runRotateAction
- 0x7253e0 PlayerObject::convertToClosestRotation
- 0x725a28 PlayerObject::updateRotation
- 0x723f78 PlayerObject::gameEventTriggered
- 0x722b10 PlayerObject::addToYVelocity
- 0x722ad0 PlayerObject::setYVelocity
- 0x7252d0 PlayerObject::playerIsFalling
- 0x725304 PlayerObject::playerIsFallingBugged
- 0x7253bc PlayerObject::isFlying
- 0x726598 PlayerObject::playBurstEffect
- 0x723198 PlayerObject::getModifiedSlopeYVel
- 0x722cdc PlayerObject::incrementJumps

These calls and fields establish that updateMove contains more than a simple horizontal-velocity integration: it branches on player modes, slope/fall state, platformer jump transitions, rotation, event dispatch, and presentation effects. The list is a call-site inventory, not a complete semantic reconstruction.

## updateJump: confirmed data flow and helper calls

The instruction stream repeatedly reads/writes:
- this + 0x978 as a double vertical-velocity field.
- mode/state bytes around 0x95d, 0x95e, 0x95f, 0x960, 0x991, 0x993, 0x995, 0x996, 0x997 and 0x999.
- this + 0xb40 and this + 0xb0c as state gates/counters.
- this + 0x9e4 and this + 0x92a as additional jump-state gates.

Observed helper calls include:
- 0x7253bc PlayerObject::isFlying
- 0x723f90 PlayerObject::flipMod
- 0x722b10 PlayerObject::addToYVelocity
- 0x722ad0 PlayerObject::setYVelocity
- 0x725304 PlayerObject::playerIsFallingBugged
- 0x7252d0 PlayerObject::playerIsFalling
- 0x7255f8 PlayerObject::runRotateAction
- 0x72e7d8 PlayerObject::flipGravity
- 0x723f78 PlayerObject::gameEventTriggered
- 0x722cdc PlayerObject::incrementJumps

## Reconstruction boundary

This evidence is sufficient to begin typed field mapping and translate the arithmetic/control-flow in slices. It is not a substitute for a complete instruction-by-instruction semantic reconstruction. In particular, do not infer a single generic jump impulse or movement acceleration from the helper list; preserve mode-specific branches and exact constants as each basic block is decoded and tested.

## Small exact helper slice now ported

- PlayerObject::playerIsFalling(float): ELF VA 0x006252d0 (Ghidra 0x007252d0). It compares vertical velocity against the supplied float threshold; gravity-flipped mode reverses the comparison as `-threshold < velocity`.
- PlayerObject::playerIsFallingBugged(): ELF VA 0x00625304 (Ghidra 0x00725304). It has a collision-aware branch using twice the double field at +0x7a8, and a separate branch that preserves the original float-vs-double precision asymmetry and optional sign inversion from +0xa69.
- Added typed C++ functions in player_fall_predicates.hpp/.cpp with regression cases for normal gravity, flipped gravity, inverted extent and collision-aware threshold selection. The raw byte flags remain represented as explicit semantic inputs until the complete PlayerObject field map is finished.


## Exact vertical-velocity quantization helper

- `PlayerObject::setYVelocity(double)`: ELF VA 0x00622AD0 (Ghidra 0x00722AD0). Raw ARM64 instructions show `FCVTZS w1,d0`, conversion back to double, fractional subtraction, multiplication by the literal at ELF VA 0x00622B00, `FRINTA`, division by the same literal, addition, and store to `this + 0x978`.
- The literal at ELF VA 0x00622B00 is a double exactly equal to 1000.0.
- `FRINTA` rounds to nearest with ties away from zero. Therefore 3.14159 becomes 3.142 and -3.14159 becomes -3.142; truncating fractional thousandths was not faithful.
- `PlayerObject::addToYVelocity(double)` at ELF VA 0x00622B10 adds to the current double at +0x978 and branches directly to `setYVelocity`.
- The C++ `PlayerCollisionContacts::setYVelocity/addToYVelocity` implementation now reproduces this quantization, with the recovered 1000.0 scale as its default.
