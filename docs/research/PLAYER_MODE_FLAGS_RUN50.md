# PlayerObject Mode-Flag Cross-Reference — Run 50

Source: ARM64 disassembly from targeted Ghidra run 50, Android64 libcocos2dcpp.so. This report cross-checks byte fields touched by PlayerObject mode-transition routines against the updateMove/updateJump access inventories.

## Mode flags with direct setter evidence

| Offset | Setter routine | Instruction evidence | Confidence |
|---:|---|---|---|
| +0x996 | PlayerObject::toggleSpiderMode | 0x00730bf8 stores w1 to [x19,#0x996] after reading the previous byte at 0x00730bdc | High: spider-mode flag |
| +0x995 | PlayerObject::toggleRobotMode | 0x007318dc stores w1 to [x19,#0x995] after reading the previous byte at 0x007318c0 | High: robot-mode flag |
| +0x991 | PlayerObject::toggleFlyMode | Routine reads this byte at 0x00730fe8 while processing the fly-mode transition | Medium: flying-mode state; setter sequence needs full block review |
| +0x992 | PlayerObject::toggleBirdMode | Routine reads this byte at 0x007312ac while processing the bird-mode transition | Medium: bird-mode state; setter sequence needs full block review |
| +0x994 | PlayerObject::toggleDartMode | Routine reads this byte at 0x00731528 and again at 0x0073155c during dart-mode transition | Medium: dart-mode state; setter sequence needs full block review |
| +0x993 | PlayerObject::toggleRollMode | Routine reads this byte at 0x007317e4 during roll-mode transition; updateTimeMod also uses it to choose the ball rotation action | Medium: roll/ball-related state, exact interpretation requires call-site context |
| +0x997 | PlayerObject::flipGravity | Routine stores w20 to [x19,#0x997] at 0x0072e804; other mode routines inspect it | High: gravity-direction/inversion state |
| +0x999 | Several mode-transition routines | toggleSwingMode, toggleFlyMode, toggleBirdMode, toggleDartMode and flipGravity clear this byte | High: shared transition/reset flag; exact semantic name not yet established |
| +0x9E4 | Several mode-transition routines | toggleSwingMode, toggleFlyMode, toggleBirdMode and toggleDartMode clear this byte | High: shared mode-transition state; exact semantic name not yet established |

The +0x991/+0x992/+0x994 reads are associated with their corresponding named transition routines, but the disassembly scan has not yet established their exact write instructions. Keep these as provisional mode-state mappings until the full basic blocks are traced.

## Cross-check against updateMove and updateJump

- updateMove reads +0x995 four times and +0x996 five times. These now have strong correspondence with robot and spider mode state respectively.
- updateJump reads +0x995 eleven times and +0x996 seven times, consistent with mode-specific jump handling.
- updateMove reads +0x991 four times, +0x992 twice, +0x993 three times, and +0x997 three times.
- updateJump reads +0x991 twice, +0x992 once, +0x993 six times, +0x994 once, and +0x997 eight times.
- The shared +0x999 and +0x9E4 fields are touched by multiple mode-transition routines and by updateJump; do not treat them as independent per-mode booleans.

## Related non-mode fields

- +0x978 is read and rewritten by flipGravity and several mode transitions, and is read frequently by updateJump. It is an 8-byte value; do not assign a scalar type or semantic label until its paired loads/stores and callers are resolved.
- +0xA70 is a pointer-sized field used by several transitions. It appears to be an object reference involved in mode setup/animation, not a primitive movement flag.
- +0xB40 is checked by toggleSpiderMode, toggleFlyMode, and toggleRobotMode and by rotation functions. It remains an unresolved shared state bit/flag.
- +0xAC8 is a frequently read/written 8-byte movement-state value in updateMove, read by updateJump, and read by spider/robot mode transitions. Preserve its 8-byte representation pending full data-flow analysis.

## Implementation constraints

1. Keep mode booleans separate in the Falkana adapter but bind them to verified original offsets only after setter/getter paths are complete.
2. Do not infer that every read in a mode-named routine is the setter for that mode. The exact write path must be identified.
3. Mode changes are stateful transitions with animation/object side effects. Do not replace them with a single enum assignment.
4. Preserve transition order relative to updateJump/updateMove and collision callbacks.

## Next reverse-engineering pass

Trace all loads and stores in the complete basic blocks of toggleFlyMode, toggleBirdMode, toggleDartMode, toggleRollMode, and toggleSwingMode. Then cross-reference constructors/reset paths to determine initial values and whether the mode flags are mutually exclusive or may coexist (e.g. dual/mode overlays).
