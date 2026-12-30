# Player Movement ARM64 Recovery (Android 2.2081)

Branch: `toolchain/reverse-engineering-lab`

## Source artifact

- GitHub Actions workflow run: `52817264463` (run #559, standalone gameplay core workflow)
- Artifact: `18248072085` (`falkana-physics-export-run48.zip`)
- Artifact downloaded and inspected on 2026-12-30.
- The artifact contains the original Android ARM64 instruction listings and normalized Ghidra p-code for both previously failed decompilations.

## Recovered function bodies

| Function | Android ELF VA | Body bytes | ARM64 instructions | Normalized p-code |
|---|---:|---:|---:|---:|
| `PlayerObject::updateMove(float)` | `0x0072b290` | 5,224 | 1,306 | 667,995 bytes |
| `PlayerObject::updateJump(float)` | `0x00734c40` | 4,224 | 1,056 | 483,078 bytes |

Files in the workflow artifact:
- `0x0072b290_updateMove.asm.txt`
- `0x0072b290_updateMove_normalize.pcode.txt`
- `0x0072b290_updateMove.variables-before.csv`
- `0x0072b290_updateMove.variables-after-reset.csv`
- `0x0072b290_updateMove.xrefs.txt`
- Corresponding `0x00734c40_updateJump.*` files.

This changes the recovery status: Ghidra's C decompiler still did not produce usable C for these two functions, but the complete instruction streams and normalized p-code are now available. They are no longer opaque or unrecoverable.

## Direct ARM64 call targets

### updateMove

Direct branch-with-link targets observed in the function body:

`0x005d8860`, `0x005d9150`, `0x005d97a0`, `0x005d9b10`, `0x006712e0`, `0x00671608`, `0x00720f68`, `0x00722d14`, `0x00723f90`, `0x007253e0`, `0x007255f8`, `0x00725a28`, `0x00726638`, `0x0072a2c4`, `0x0072adf8`, `0x00c1f0cc`, `0x00e153b8`, `0x00e18ba4`, `0x00e18d28`.

The function reads and writes platformer movement state, including `+0xAC8` (platformer X velocity), and reads slope, ice, input arbitration, dash, ground, force, and player-mode flags. Preserve the source's sequential state mutation: the left/right arbitration and sliding/acceleration branches affect later decisions in the same call.

### updateJump

Direct branch-with-link targets observed in the function body:

`0x005d9150`, `0x005d97a0`, `0x00671608`, `0x006ec690`, `0x006ef480`, `0x00720b38`, `0x00720f68`, `0x00722ad0`, `0x00722b10`, `0x00722cdc`, `0x00723198`, `0x00723f78`, `0x00723f90`, `0x007252d0`, `0x00725304`, `0x0072537c`, `0x007253bc`, `0x007255f8`, `0x00726598`, `0x00726638`, `0x00726688`, `0x0072e7d8`, `0x00734b88`, `0x00e153b8`, `0x00e18ba4`.

The instruction stream directly confirms state access for buffered jump, vehicle modes, gravity, slope, velocity, grounded/boosted state, jump counters, and related timers. It also calls the process RNG at `0x005d97a0`; its call order and writes to the jump random-state fields must remain serial and deterministic.

## Cross-checks and porting constraints

- iArtie's public 2.2081 reconstruction has non-stub `updateJump` and `updateMove` bodies, useful as a control-flow reading aid, but its README says the project has never been compiled and some large methods may be incomplete or inaccurate.
- GDP's `2.2` branch supplies detailed jump and rotation behavior, but does not contain a standalone `updateMove` implementation.
- Neither external project is proof of parity with this Android binary. Do not wholesale-copy their sources or their Cocos2d class layout.
- Falkana's current `PlayerState` is intentionally smaller than the original `PlayerObject`; these functions require a typed state adapter for the recovered fields and explicit side-effect callbacks.
- The call targets above must be resolved to symbols and their field/callback effects before the movement routines are connected to the live game loop.
- The earlier modular `PlayerUpdatePort`, velocity, jump, and force components are supporting pieces, not a claim that the complete four-function movement bundle has been ported.

## Remaining work for the requested four-function bundle

1. Resolve the ARM64 call targets and map every accessed field to a typed Falkana state member.
2. Port `updateTimeMod` and both `updateRotation` overloads against the Android binary, using iArtie/GDP only as secondary references.
3. Port `updateJump` and `updateMove` from the recovered ARM64 control flow, preserving RNG, exact float/double operation order, and callback sequencing.
4. Add mode-specific deterministic tests and compare traces against the recovered Android behavior.
5. Integrate the four routines into one ordered player-update adapter, then run native tests and Android ARM64 build.

No full four-function integration or Android parity is claimed by this recovery note.
