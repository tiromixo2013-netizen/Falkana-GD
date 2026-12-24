# Original Geometry Dash 2.2081 gameplay reconstruction map

## Evidence source
- Binary: `libcocos2dcpp.so` (Android ARM64, GD 2.2081).
- Dropbox extraction: `/GeometryDash/Falkana-GD-Extraction/full-library`.
- Ghidra enumerated **26,604 functions**; **26,449 decompilations succeeded**, **155 failed**.
- Export contains 267 C source chunks, 16 executable memory blocks (17,869,614 bytes), and 2,469,591 decoded instructions.
- The decompiler output is C-like evidence, not a compilable C++ source tree. It still needs ABI/type/class-layout/global reconstruction and replacement of Cocos runtime calls.

## Confirmed gameplay execution path

1. `GJBaseGameLayer::update(float)` — VA 0x0099D808, chunk 85, 4,392 bytes.
   - Computes a modified frame delta.
   - Can split a large delta into multiple simulation substeps.
   - Runs queued gameplay commands, resets per-step ring/collision logs, and calls the effect manager's pre-collision hook.
   - Updates player internal actions, calls `checkCollisions`, updates special player state/rotation, processes spawn objects, runs post-collision hooks, camera and effect updates.
2. `PlayerObject::update(float)` — VA 0x0073F4D8, chunk 36, 3,280 bytes.
   - Updates jump state and vertical velocity.
   - Computes horizontal movement from the current mode/speed and applies position deltas.
   - Uses mode-specific movement branches; calls `updateMove` in the relevant moving mode.
3. `GJBaseGameLayer::checkCollisions(PlayerObject*, float, bool)` — VA 0x00994970, chunk 85, 3,956 bytes.
   - Performs player-vs-level collision processing and invokes player collision response routines.
4. `GJBaseGameLayer::collisionCheckObjects(PlayerObject*, vector*, int, float)` — VA 0x0098B734, chunk 84, 4,104 bytes.
   - Processes candidate game objects for collision.
5. `PlayerObject::collidedWithObjectInternal(float, GameObject*, CCRect, bool)` — VA 0x0072EA78, chunk 35, 6,728 bytes.
   - Uses player/object bounding rectangles, previous object position and movement deltas, slope geometry and collision-state flags to resolve contact.
6. `PlayerObject::hitGround(GameObject*, bool)` — VA 0x0072CFD0, chunk 35, 1,620 bytes.
   - Resets vertical velocity, updates ground/contact state, emits game events and handles landing animation/particle state.
7. Directional contact routines: `updateCollideBottom/Top/Left/Right` at 0x0072332C, 0x0072338C, 0x007233EC and 0x00723454; `updateCollide` at 0x00724310.

## Additional recovered gameplay entry points
- `PlayLayer::init`: 0x006E5FD0 (chunk 27).
- `PlayLayer::setupHasCompleted`: 0x006DC284 (chunk 27).
- `PlayLayer::createObjectsFromSetupFinished`: 0x006D7CB0 (chunk 27).
- `PlayLayer::levelComplete`: 0x006D0B5C (chunk 26).
- `PlayLayer::destroyPlayer`: 0x006D1AE8 (chunk 26).
- `PlayLayer::resetLevel`: 0x006E5158 (chunk 27).
- `GJBaseGameLayer::playerTouchedObject`: 0x009877E0 (chunk 84).
- `GJBaseGameLayer::playerTouchedTrigger`: 0x00987514 (chunk 84).
- `GJBaseGameLayer::handleButton`: 0x0098C758 (chunk 84).
- `GJBaseGameLayer::processQueuedButtons`: 0x0098C9BC (chunk 84).
- `GJBaseGameLayer::processCommands`: 0x0098CAA0 (chunk 84).

## Important recovery gaps
- `PlayerObject::updateMove(float)` at 0x0072B290 is enumerated but Ghidra failed to decompile it (5,224-byte body). Its machine code and assembly are preserved in the extraction and must be reconstructed from AArch64 instructions.
- Some mode transitions and helpers also failed decompilation; these are not evidence that the behavior is absent.
- The class field offsets visible in the decompiler are binary-layout clues, not yet safe C++ member declarations.
- Cocos calls, virtual dispatch slots, engine scheduler, node transforms, and rendering are still dependencies to map onto Axmol adapters.

## Axmol porting boundary
Keep gameplay state/update/collision logic separate from rendering and scene ownership. Reconstruct typed gameplay interfaces first (player state, object state, collision geometry, triggers, level setup, checkpoints, completion/death), then implement Axmol-facing adapters for transforms, scheduling, input and rendering. Do not compile the raw decompiler output or bind the original Cocos shared library into the Axmol runtime.

## Preserved source
See `original-gameplay-core.decompiled.c` for selected original decompiler output, including the core update, collision, input, setup, checkpoint and completion routines. Source blocks retain their Ghidra addresses and ABI comments.
