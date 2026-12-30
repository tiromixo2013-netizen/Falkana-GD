# PlayerObject Mode-Flag Cross-Reference — Run 50

Source: ARM64 disassembly from targeted Ghidra run 50, Android64 libcocos2dcpp.so. This report cross-checks byte fields touched by PlayerObject mode-transition routines against the updateMove/updateJump access inventories.

## Mode flags with direct setter evidence

| Offset | Setter routine | Instruction evidence | Confidence |
|---:|---|---|---|
| +0x996 | PlayerObject::toggleSpiderMode | 0x00730bf8 stores w1 to [x19,#0x996] after reading the previous byte at 0x00730bdc | High: spider-mode flag |
| +0x995 | PlayerObject::toggleRobotMode | 0x007318dc stores w1 to [x19,#0x995] after reading the previous byte at 0x007318c0 | High: robot-mode flag |
| +0x991 | PlayerObject::toggleFlyMode | Reads previous value at 0x00730f78 and stores w21 at 0x00730f94 through [x0,#0x991] | High: flying-mode flag |
| +0x992 | PlayerObject::toggleBirdMode | Reads previous value at 0x00731240 and stores w21 at 0x00731258 through [x0,#0x992] | High: bird-mode flag |
| +0x994 | PlayerObject::toggleDartMode | Reads previous value at 0x007314b8 and stores w20 at 0x007314d4 through [x0,#0x994] | High: dart-mode flag |
| +0x993 | PlayerObject::toggleRollMode | Reads previous value at 0x0073174c and stores w20 at 0x00731768 through [x0,#0x993] | High: roll-mode flag; updateTimeMod also checks it before the ball rotation action |
| +0x997 | PlayerObject::flipGravity | Routine stores w20 to [x19,#0x997] at 0x0072e804; other mode routines inspect it | High: gravity-direction/inversion state |
| +0x999 | Several mode-transition routines | toggleSwingMode, toggleFlyMode, toggleBirdMode, toggleDartMode and flipGravity clear this byte | High: shared transition/reset flag; exact semantic name not yet established |
| +0x9E4 | Several mode-transition routines | toggleSwingMode, toggleFlyMode, toggleBirdMode and toggleDartMode clear this byte | High: shared mode-transition state; exact semantic name not yet established |

The setter instructions for +0x991, +0x992, and +0x994 use x0 directly because the incoming this-pointer has not yet been copied to x19 at those instruction addresses. Including both register forms establishes the setter paths.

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


## Additional direct evidence: swing flag and transition scaling

The complete Run 50 disassembly pass confirms a dedicated swing-mode byte:

| Offset | Setter routine | Instruction evidence | Confidence |
|---:|---|---|---|
| +0x99C | PlayerObject::toggleSwingMode | Reads the previous byte at 0x00730838 and stores the requested value at 0x00730858 through [x0,#0x99C]; it reads the resulting byte again at 0x007308AC | High: swing-mode flag |

This fills the previous gap: toggleSwingMode does have its own direct mode setter, at +0x99C. updateJump also reads +0x99C twice in the Run 50 access inventory.

### Shared transition side effects observed in disassembly

When disabling swing, fly, bird, or dart mode, each routine follows the same numeric transition pattern:

1. Load the 8-byte value at +0x978.
2. Multiply it by the double constant 0.5.
3. Store the 8-byte result back to +0x978.
4. Clear bytes +0x9E4, +0x999, and +0x7C3.
5. Call the shared follow-up routine at 0x0072E240.

This is direct instruction evidence (e.g. swing: 0x00730874–0x007308A8; fly: 0x00730FB0–0x00730FE4; bird: 0x00731274–0x007312A8; dart: 0x007314F0–0x00731524). Do not rename +0x978 or infer its physical meaning yet; only its 8-byte width and halving behavior on these disable paths are established.

### Reset-path boundary

Run 50 includes C output for PlayLayer::resetLevel (0x006E5158) and GJBaseGameLayer::resetLevelVariables (0x0098A930). The latter resets broad game-layer collections/state and calls PlayerObject::releaseAllButtons for both player pointers. The inspected output does not directly show stores to PlayerObject mode bytes +0x991–+0x99C. Therefore it is not evidence that these mode flags are initialized or cleared by resetLevelVariables. PlayerObject constructor/initialization and explicit player reset paths remain to be located.


## Run 51 lifecycle verification (2026-12-30)

Source: Targeted Ghidra Run 51, artifact `falkana-targeted-ghidra-recovery-52826586389`, SHA-256 `669e01741aae69994895ba67590c7a1b83d03c80e751ea304a7a414378703050`. The artifact contains 1,302 files; the lifecycle scan matched 21 PlayerObject methods. Relevant C outputs: `0x0073e8b0_create`, `0x0073d500_init`, `0x007322fc_resetObject`, and `0x00732260_resetStateVariables`.

### Object construction and initial mode bytes

- `PlayerObject::create` allocates `0xC40` bytes, initializes the PlayerObject/Cocos2d object fields, then calls `init(...)`; on successful init it autoreleases the object.
- In the create/constructor path, byte offsets +0x991 through +0x99C are explicitly initialized to zero, including the mode bytes previously identified (Fly +0x991, Bird +0x992, Roll +0x993, Dart +0x994, Robot +0x995, Spider +0x996, gravity direction +0x997, Swing +0x99C). This establishes their initial zero state for a freshly created object.
- The same constructor initializes +0x978 as an 8-byte zero value, +0x908 as an 8-byte zero value, +0x9BC as a zero byte, +0x9CC from a constant, and +0xAC8/+0xA70 as zeroed 8-byte fields.

### init versus resetObject

- `PlayerObject::init` sets +0x9CC from a speed/time-mod constant and, later in the routine, clears +0x9F4, +0x999, +0x9E4, and +0x998. It does not directly clear the mode bytes +0x991–+0x997 or +0x99C in the inspected C output.
- `PlayerObject::resetObject` is a much broader gameplay reset. It clears +0xAC8, +0x9A8/+0x9B0, several movement/transition bytes, sets +0x9E4 to 1, clears +0x999, +0x7C3 and +0x998, resets +0x908 and +0xA70, calls `flipGravity(false,false)`, calls `switchedToMode(6)`, resets scale/rotation, and restores the time modifier through `updateTimeMod`.
- Important distinction: resetObject does not visibly store zero directly to every mode byte +0x991–+0x997/+0x99C. Its call to `switchedToMode(this,6)` is the central mode-transition path and must be inspected before claiming which flags it clears. The next targeted pass now exports `switchedToMode` at `0x00730A6C`.
- `resetStateVariables` clears numeric movement/state fields +0xB44, +0xB48, +0xB50, +0xB4C, +0xAAC, +0xAB4, +0xAB8, +0xABC, +0xAC0, +0xB58 and resets the associated point and ordered map. This is a distinct helper called by resetObject.

### Interpretation boundary

The constructor's zero stores establish initial object state, not the semantic meaning of each byte. In particular, +0x997 is the gravity-direction/inversion byte based on the `flipGravity` setter, while +0x99C is the Swing mode byte based on `toggleSwingMode`. Other offsets retain the earlier setter-based labels. Do not assume `init` and `resetObject` are interchangeable, and do not map +0x978 to a named physics quantity until the central mode transition and its consumers are inspected.
