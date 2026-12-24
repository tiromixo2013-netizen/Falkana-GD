# GD 2.2081 ARM64 — updateJump native call graph

## Source and identity

- Binary: Android ARM64 `libcocos2dcpp.so`
- ELF VA: `0x00634c40`
- Ghidra image VA: `0x00734c40` (the archived listing uses a +`0x00100000` image-base adjustment)
- Function size: 4,224 bytes
- Disassembly source: `Falkana-GD-Extraction/full-library/disassembly/part-00036.asm.txt`
- Function index: `full-library/functions.tsv` identifies `00734c40 updateJump`, chunk 36.
- This is instruction-level evidence. It is not a portable C++ implementation.

## Direct call graph

The calls below were collected from the complete 4,224-byte function block and resolved against the extraction's function index. Addresses are Ghidra VAs.

| Ghidra VA | Resolved symbol | Evidence / role |
|---|---|---|
| `0x005d97a0` | `rand()` | random input used in the jump routine |
| `0x007253bc` | `PlayerObject::isFlying()` | flight-mode branch |
| `0x00725304` | `PlayerObject::playerIsFallingBugged()` | falling-state branch gates |
| `0x00723f90` | `PlayerObject::flipMod()` | gravity direction multiplier |
| `0x00722b10` | `PlayerObject::addToYVelocity(double,int)` | velocity deltas with reason codes |
| `0x00722ad0` | `PlayerObject::setYVelocity(double,int)` | velocity assignments/clamps with reason codes |
| `0x007252d0` | `PlayerObject::playerIsFalling(float)` | threshold-based falling check |
| `0x007255f8` | `PlayerObject::runRotateAction(bool,int)` | rotation action branch |
| `0x00e153b8` | `FUN_00e153b8` | unresolved local helper; signature not inferred |
| `0x00671608` | `CCAnimatedSprite::tweenToAnimation(string,float)` | animation side effect |
| `0x00726598` | `PlayerObject::playBurstEffect()` | visual effect side effect |
| `0x00723f78` | `PlayerObject::gameEventTriggered(int,int)` | game-event dispatch |
| `0x00720f68` | `FUN_00720f68` | unresolved local helper; signature not inferred |
| `0x0072537c` | `PlayerObject::playerIsMovingUp()` | direction predicate |
| `0x00e18ba4` | `operator delete(void*)` | temporary object cleanup |
| `0x0072e7d8` | `PlayerObject::flipGravity(bool,bool)` | gravity flip path |
| `0x00723198` | `PlayerObject::getModifiedSlopeYVel()` | slope-adjusted velocity |
| `0x00720b38` | `FUN_00720b38` | unresolved local helper; signature not inferred |
| `0x00722cdc` | `PlayerObject::incrementJumps()` | jump counter |
| `0x00726638` | `PlayerObject::isInNormalMode()` | normal-mode gate |
| `0x00726688` | `PlayerObject::animatePlatformerJump(float)` | platformer jump animation |
| `0x00734b88` | `PlayerObject::spiderTestJump(bool)` | spider-mode test |
| `0x006ef480` | `GameManager::sharedState()` | game-manager access |
| `0x006ec690` | `GameManager::setGameVariable(char const*,bool)` | game-variable side effect |
| `0x005d9150` | `__stack_chk_fail()` | compiler stack-canary failure path |

The function index confirms symbol names for the resolved targets. The three `FUN_...` entries remain unresolved and must not be assigned guessed C++ signatures.

## State touched

The native routine reads/writes these original PlayerObject offsets (hex). They are raw offsets only; this list does not assign unverified member names or scalar types:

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

Known offsets already independently represented in Falkana include gravity `+0x7a8`, Y velocity `+0x978`, ship/bird/swing flags `+0x991/+0x992/+0x994`, and game-layer pointer `+0xc18`. Other offsets must remain opaque until corroborated by constructors, accessors, multiple callsites, or class-layout evidence.

## Confirmed control-flow families

The machine code is not a single jump impulse. It contains separate control-flow paths for:

- non-flight movement and mode-specific jump handling;
- buffered jump state and jump counters;
- gravity-flipped velocity thresholds;
- robot, spider, and platformer branches;
- slope-adjusted velocity;
- falling-state and safe/blocked-state gates;
- rotation and animation transitions;
- game-event notifications and burst effects;
- game-manager/game-variable interactions.

The helper calls show why a simple `if (onGround) velocity = jumpSpeed` port is not equivalent to the original routine. Several paths mutate multiple state bytes, dispatch events, update jump counters, and invoke animation/runtime services.

## Integration status and next safe slice

The current `Gd22PlayerMotionPhaseAdapter` reads a verified snapshot, applies an explicitly requested Set/Add Y-velocity command, and computes a `GroundJumpRoute`. It does **not** execute the native `updateJump` branch graph, does not implement the native side effects above, and must not be described as a complete jump implementation.

Next implementation sequence:

1. Recover the three unresolved local helper bodies and the literal-pool constants used by `updateJump`.
2. Trace and document each branch's exact field reads/writes, beginning with one bounded mode path.
3. Port only a branch whose helpers, field widths, and side effects are all understood; keep event outputs explicit and keep old Cocos object calls outside Axmol objects.
4. Add trace-based tests for the ported branch before wiring it into the production phase callback.
5. Keep `runComplete()` refusing to execute until every required gameplay phase has a real implementation.

No jump branch is claimed as ported or playable by this document.
