# Geometry Dash 2.2081 ARM64 physics extraction — findings

Source artifact: GitHub Actions run 47440308407, artifact 15898316095.
Input: verified Android ARM64 `libcocos2dcpp.so` from the user's public 2.2081 APK.
Ghidra analysis completed and exported 250 candidate functions from 4,541 gameplay-related strings.

## Address convention

The Ghidra image addresses in the export are offset by +0x100000 relative to the ELF virtual addresses recorded in the earlier map. For this export, use:

`ELF_VA = Ghidra_VA - 0x100000`

Do not apply this correction twice. Preserve both values in future notes and validate against ELF program headers before using an address in runtime code.

## Confirmed decompilation observations

### PlayerObject::propellPlayer

- Ghidra address: `0x00729690`; corresponding ELF VA: `0x00629690`.
- The decompiler produced C-like output for `PlayerObject::propellPlayer(float, bool, int)`.
- It sets several byte-sized player state fields at object offsets `0x9f4`, `0x9e4`, `0x999`, `0x7c3`, `0x988`, and `0x989`.
- It obtains a direction/sign from `flipMod(this)`, then calls `setYVelocity(param_1 * 16.0 * sign * sizeFactor)`.
- The size factor is 1.0 when the float at `this+0x9c8` equals 1.0, otherwise it uses a binary constant at `0x00729908` (Ghidra VA).
- Remaining code branches into rotation, bump/jump/fall animations, streak activation, and updates a stored player position.
- These are observed implementation details, not yet a complete semantic mapping of every field or constant.

### PlayerObject::updateDashAnimation

- Ghidra address `0x00723658`; ELF VA `0x00623658`.
- Decompilation succeeded.
- It derives a 1–12 animation frame index from the player's X position at `this+0xa70`, the player scale at `this+0x9cc`, and a speed-related value queried from the game layer.
- It selects `playerDash2_%03d.png` and `playerDash2_outline_%03d.png` sprite frames when the frame index changes.
- This is animation/render behavior, not the authoritative movement solver.

### PlayerObject::updatePlayerShipFrame

- Ghidra address `0x007284cc`; ELF VA `0x006284cc`.
- This method was identified as a successfully decompiled candidate in the export; inspect its full body before porting ship animation behavior.

## Critical functions still unresolved

The following high-priority functions were located, but the current Ghidra export reports a decompiler failure for them (Low-level Error: Overriding symbol with different type size) and supplies ARM64 disassembly instead:

- `updateJump`: Ghidra `0x00734c40`, ELF `0x00634c40`.
- `updateMove`: Ghidra `0x0072b290`, ELF `0x0062b290`.
- `ringJump`: Ghidra `0x0073bc08`, ELF `0x0063bc08`.
- `flipGravity`: validate its exact function entry in the priority export before relying on the previous address note.
- `collidedWithObjectInternal`: disassembly exists; the semantic body is not yet reconstructed.
- `collidedWithSlopeInternal`: not yet successfully resolved in the priority pass.

Do not replace these with guessed C++ or claim RobTop parity from function names alone.

## Additional useful disassembly

- `playerIsFallingBugged` at Ghidra `0x00725304` (ELF `0x00625304`) reads multiple player state bytes and vertical-velocity-related fields at offsets `0x7a8` and `0x978`; it has branches for special player states and gravity orientation.
- `getModifiedSlopeYVel` at Ghidra `0x00723198` (ELF `0x00623198`) reads values at offsets `0xa70`, `0x580`, and `0x98c`, compares a difference against constants, and returns a scaled float. Its constants and full calling context must be resolved before porting.
- `addToYVelocity` at Ghidra `0x00722b10` (ELF `0x00622b10`) adds its float argument to the double at `this+0x978` and branches to a shared setter/helper at Ghidra `0x00722ad0` (ELF `0x00622ad0`).

## Next engineering gate

1. Fix Ghidra's conflicting type-size/decompiler issue for the critical functions, or export a reproducible instruction-level control-flow and constant-reference map for each one.
2. Recover field meanings from constructor/init functions, access patterns, and call sites; do not assign meanings to offsets from one function alone.
3. Build focused tests for jump buffering, gravity inversion, ship/UFO/ball/wave/robot/spider/swing modes, slope contact, pads/rings, and collision ordering against captured reference behavior.
4. Only then integrate the authoritative deterministic simulation into Axmol. Keep rendering-only motion/depth capture separate from gameplay state; do not run physics and collision out of order on worker threads.
5. Keep the existing Vulkan temporal motion/depth pipeline experimental until per-pixel output and Adreno 610 performance are measured.

The extraction is useful research evidence, not a finished gameplay port and not proof that the complete game is playable.


## Fresh full Ghidra pass — workflow 50921834686 (2026-12-21)

The verified APK was re-downloaded, SHA-256 checked, and the ARM64 ELF was analyzed again. The Ghidra decompilation job completed successfully and uploaded artifact `geometry-dash-2.2081-native-physics-research` (artifact ID `17488589345`).

Newly confirmed readable C output in `physics-candidates.c.priority.c`:

- `PlayerObject::collidedWithObjectInternal(float, GameObject*, CCRect, bool)`: ELF VA `0x0062ea78`, size 6768 bytes; decompilation normalized successfully.
- `PlayerObject::spiderTestJumpInternal(bool)`: ELF VA `0x00633ef4`, size 3208 bytes; decompilation normalized successfully.
- `GJBaseGameLayer::collisionCheckObjects(PlayerObject*, vector<GameObject*>*, int, float)`: ELF VA `0x0088b734`, size 4132 bytes; decompilation normalized successfully.
- `PlayerObject::gameEventTriggered(int, int)`: ELF VA `0x00623f78`, size 24 bytes; decompilation normalized successfully.

The two collision routines are coupled to the original GameObject vtable, PlayerObject state, CCRect/CCPoint semantics, per-frame vectors, and GJBaseGameLayer state. The Spider path also uses original player flags, portal bounds, virtual bounds/position calls, arrays, and collision data. Their readable decompilation is evidence for reconstructing contracts; it is not a safe direct call interface or a finished portable implementation.

Still unresolved by C normalization (ARM64 fallback retained):

- `PlayerObject::ringJump`: ELF VA `0x0063bc08`.
- `PlayerObject::updateJump`: ELF VA `0x00634c40`.
- `PlayerObject::flipGravity`: ELF VA `0x0062e7d8`.
- `PlayerObject::updateMove`: ELF VA `0x0062b290`.

The successful output does not recover the complete PlayerObject/GameObject layouts or constructor/destructor ownership contracts. Do not wire these methods through raw pointers. The next safe porting target is a typed collision/Spider behavior interface whose inputs and side effects are recovered from the complete call graph and whose object callbacks are supplied by the Axmol compatibility layer.
