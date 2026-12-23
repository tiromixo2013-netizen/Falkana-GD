# Geometry Dash 2.2081 ARM64 — PlayerObject::updateJump recovery

## Scope and evidence

This note records the next source-recovery step for the Android ARM64 target. It does not claim that jump physics has been ported or that gameplay is complete.

- Target: Geometry Dash Android 2.2081, ARM64, original `libcocos2dcpp.so`.
- Native ELF virtual address: `0x00634c40`.
- Ghidra image address in the archived extraction: `0x00734c40`.
- Evidence: `physics-candidates.c.priority.c` from the archived Ghidra research artifact, function block beginning `PRIORITY FUNCTION GhidraVA=00734c40 ELFVA=00634c40 : updateJump`.
- Ghidra normalization/decompilation failed with: `Overriding symbol with different type size`; the artifact therefore contains an ARM64 disassembly fallback, not a trustworthy C++ decompilation.
- The extracted function block spans 1,226 lines through its return/epilogue. This is enough to trace branches and field accesses, but not to safely recreate its semantics without resolving helper routines and field meanings.

## Confirmed machine-level shape

- `x0` is the PlayerObject pointer on entry; it is retained in `x19`.
- The input `dt` is copied from `s0` into `s11`.
- Stack frame size is `0xa0`; callee-saved integer and SIMD registers are preserved.
- The function reads/writes the following byte offsets relative to the original PlayerObject pointer. These are raw observed offsets, not a declaration that all corresponding C++ member names or types are known:

```
0x05e4 0x0648 0x0668 0x0688 0x0708 0x0798 0x07a0 0x07a8
0x07c2 0x07c3 0x07c8 0x07d8 0x0810 0x0878 0x0880 0x0888
0x092a 0x095d 0x095e 0x095f 0x0960 0x0968 0x096c 0x0970
0x0974 0x0978 0x0988 0x0989 0x098c 0x0991 0x0992 0x0993
0x0994 0x0995 0x0996 0x0997 0x0999 0x099c 0x09bc 0x09c8
0x09cc 0x09e4 0x09e8 0x09f4 0x0a70 0x0ac8 0x0ad0 0x0ad1
0x0ad2 0x0b0c 0x0b10 0x0b28 0x0b29 0x0b2a 0x0b2b 0x0b40
0x0b54 0x0c18 0x0c34
```

The already documented offsets for gravity (`0x07a8`), Y velocity (`0x0978`), ship/bird/swing flags (`0x0991/0x0992/0x0994`), and game-layer pointer (`0x0c18`) are present in this function too. Other offsets must remain unnamed until corroborated by class layout evidence and instruction use.

## Helper calls resolved from the same extraction

The disassembly calls several helper routines whose labels are available elsewhere in the same Ghidra output:

| ELF VA | Resolved routine |
|---|---|
| `0x0062e7d8` | `PlayerObject::flipGravity` |
| `0x00623f90` | `PlayerObject::flipMod` |
| `0x00622ad0` | `PlayerObject::setYVelocity` |
| `0x00622b10` | `PlayerObject::addToYVelocity` |
| `0x00625304` | `PlayerObject::playerIsFallingBugged` |
| `0x006253bc` | `PlayerObject::isFlying` |
| `0x006255f8` | `PlayerObject::runRotateAction` |
| `0x00623198` | `PlayerObject::getModifiedSlopeYVel` |

Other call targets observed inside this function still need symbol/type recovery before they can be represented as safe Axmol-side services. In particular, the routine contains calls into game/event, sprite/action, time/random, and object/runtime paths. Do not cast unresolved targets to guessed C++ signatures.

## Behavior families visible in the control flow

The native function contains distinct paths for flight and non-flight modes, with branches involving ship, bird, swing, ball, spider, robot, gravity inversion, platformer movement, slope state, buffered jumps, ring-jump state, and event notifications. The GDP 2.2 `PlayerObject_updateJump.cpp` provides readable names and a useful structural cross-reference for these families, but it is a separate source project/version and is not proof that every branch or constant matches the 2.2081 Android binary.

## Porting constraints

1. Do not replace `Core/PlayerMotionKernel` with the GDP function as a single copy/paste. Its current state model does not represent the full native state touched here.
2. Do not bind raw offsets to Axmol `Node` objects. These offsets apply only to validated original RobTop PlayerObject memory.
3. Before implementation, resolve every called helper used by a selected branch, establish field widths/types, and compare the branch predicates/constants against the native disassembly.
4. Implement branch-sized units behind a typed shadow-state adapter; preserve event outputs as explicit simulation events rather than invoking old Cocos objects.
5. Keep the complete 15-phase callback gate intact. A partial jump implementation must not be used to fabricate the missing BaseGameLayer callbacks.
6. Gameplay completion still requires an Android Vulkan run exercising input, jump modes, collision, death/retry, and level completion.

## Current conclusion

The Android ARM64 artifact now supplies an exact instruction-level starting point for `updateJump`, but the function is not yet reconstructed as portable C++. The next safe implementation slice is to resolve the remaining helper targets and field semantics, then port and test one fully bounded branch at a time against the native trace.

## Additional call-target recovery (corrected VA mapping)

The Ghidra listing uses an image base offset of +\`0x00100000\` relative to the ELF virtual addresses. Applying that mapping and checking the archived dynamic symbol table resolves additional calls:

| Disassembly target (Ghidra VA) | ELF VA | Resolved routine |
|---|---|---|
| \`0x00720b38\` | \`0x00620b38\` | no exact exported symbol found; retain unresolved |
| \`0x00720f68\` | \`0x00620f68\` | no exact exported symbol found; retain unresolved |
| \`0x00722cdc\` | \`0x00622cdc\` | \`PlayerObject::incrementJumps()\` |
| \`0x007252d0\` | \`0x006252d0\` | \`PlayerObject::playerIsFalling(float)\` |
| \`0x0072537c\` | \`0x0062537c\` | \`PlayerObject::playerIsMovingUp()\` |
| \`0x00726598\` | \`0x00626598\` | \`PlayerObject::playBurstEffect()\` |
| \`0x00726638\` | \`0x00626638\` | \`PlayerObject::isInNormalMode()\` |
| \`0x00726688\` | \`0x00626688\` | \`PlayerObject::animatePlatformerJump(float)\` |
| \`0x00734b88\` | \`0x00634b88\` | \`PlayerObject::spiderTestJump(bool)\` |
| \`0x00671608\` | \`0x00571608\` | \`CCAnimatedSprite::tweenToAnimation(std::string, float)\` |
| \`0x006ec690\` | \`0x005ec690\` | \`GameManager::setGameVariable(char const*, bool)\` |
| \`0x006ef480\` | \`0x005ef480\` | \`GameManager::sharedState()\` |

Targets \`0x005d9150\`, \`0x005d97a0\`, \`0x00e153b8\`, and \`0x00e18ba4\` remain unresolved from the available exported symbol table. The first two appear to be local/template or compiler-generated code; the latter two are in the bundled crypto/library address range. Do not interpret any of these as PlayerObject methods without additional evidence.

This recovery expands the dependency graph but does not make the function portable yet: the remaining unknown calls, exact member semantics, and runtime side effects still need resolution.
