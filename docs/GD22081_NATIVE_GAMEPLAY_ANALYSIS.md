# Geometry Dash 2.2081 ARM64 native gameplay analysis

## Verified input recovered from the existing extraction workflow

- Source artifact: `gd2081-native-analysis-inputs` (workflow run 50921834686).
- Native library: `libcocos2dcpp.so`.
- ELF: 64-bit, little-endian, AArch64, ET_DYN.
- Extracted file size: 19,077,352 bytes.
- Extracted library SHA-256: `dda3752ab3a912fd2293561e157ecc98eca799056abd9223a331c1c514175df7`.
- The library has a direct `DT_NEEDED` dependency on `libGLESv2.so`; it is not a Vulkan-ready Axmol library.
- The original Cocos implementation is compiled into this shared object. The binary is not merely a set of undefined Cocos imports that can be satisfied by linking Axmol.

## Verified original function locations (ELF virtual addresses)

| Original symbol | ELF VA | Size |
|---|---:|---:|
| `PlayerObject::spiderTestJumpInternal(bool)` | `0x00633ef4` | 3208 |
| `PlayerObject::updateJump(float)` | `0x00634c40` | 4284 |
| `PlayerObject::updateMove(float)` | `0x0062b290` | 5512 |
| `PlayerObject::flipGravity(bool,bool)` | `0x0062e7d8` | 520 |
| `PlayerObject::collidedWithObjectInternal(float,GameObject*,CCRect,bool)` | `0x0062ea78` | 6768 |
| `PlayerObject::ringJump(RingObject*,bool)` | `0x0063bc08` | 2972 |
| `GJBaseGameLayer::collisionCheckObjects(PlayerObject*,vector<GameObject*>*,int,float)` | `0x0088b734` | 4132 |
| `PlayerObject::gameEventTriggered(int,int)` | `0x00623f78` | 24 |
| `CCNode::getPosition()` | `0x00aca8c0` | 8 |
| `CCNode::setPosition(CCPoint const&)` | `0x00aca8c8` | 32 |

These addresses are from the verified 2.2081 ELF symbol table and must not be reused against another game build or ABI.

## PlayerObject fields observed in decompiled original routines

These are field offsets in the original RobTop object, not Axmol object offsets:

- `+0x07a8`: gravity scalar read by falling predicates.
- `+0x07e0`: reference height read by safe-flip logic.
- `+0x0978`: Y velocity.
- `+0x0997`: gravity-flipped flag.
- `+0x099b`, `+0x0b40`, `+0x099c`, `+0x0549`: state flags routing `playerIsFallingBugged` through its fallback path.
- `+0x0a69`: upside-down flag.
- `+0x0a70`: current height used by slope/safe-flip calculations.
- `+0x0c18`: owning `GJBaseGameLayer*` used by `gameEventTriggered` and gravity/event paths.

Never reinterpret these offsets as fields of Axmol `Node` or a C++ compatibility wrapper. They are valid only for the original 2.2081 PlayerObject layout.

## Confirmed behavior already represented in Falkana

The current branch already has engine-independent ports/tests for:
- `flipMod`.
- `isSafeFlip`.
- `playerIsFalling` and the special `playerIsFallingBugged` branches.
- `isFlying`.
- modified slope Y velocity.
- Y-velocity quantization / add-to-velocity.
- step-plan scaffolding.

The existing `Gd22CollisionVTableContract.h` records 41 indirect dispatch sites in `collisionCheckObjects`, and 35 resolved sites in `checkCollisions`. The unresolved slots/receivers remain explicitly unresolved.

## Decompilation confidence and remaining work

- Ghidra C output succeeded for `gameEventTriggered`, `spiderTestJumpInternal`, `collidedWithObjectInternal`, and `collisionCheckObjects`.
- The first normalized C decompilation attempt failed for `ringJump`, `updateJump`, `updateMove`, and `flipGravity` with a Ghidra type-size conflict. Their symbol ranges and ARM64 instructions are still available in the extraction artifact; do not treat a missing C listing as missing native code.
- The large `spiderTestJumpInternal` and collision routines still call original Cocos virtual methods, use original `CCRect` / `CCPoint` / `CCArray` storage and original GameObject state. Copying their decompiler output into Falkana as-is would be invalid.
- The next safe integration slice is to define and validate the original-object ABI boundary and the Cocos operation bridge for the exact virtual calls used by these routines, then port one complete gameplay routine at a time with original-vs-port differential tests.
- Do not blindly patch original vtables or redirect original Cocos pointers to Axmol nodes. The receiver's concrete class, lifetime, ownership, method ABI, and return-value layout must be proven for each callsite.
- Do not claim the original gameplay is playable until the original update/collision pipeline and its required Cocos services are connected and tested.

## Source artifacts

The extracted analysis inputs and Ghidra research outputs are retained in GitHub Actions artifacts from run 50921834686. This document records findings from those artifacts; it does not claim that the original gameplay binary has already been linked into `libFalkana.so`.


## Added bounded ABI reader

`EngineAdapter/Gd22081PlayerObjectSnapshotReader.h` now reads the confirmed physics scalar fields into a typed snapshot using bounded `memcpy` reads. It fails closed for null/truncated byte ranges and does not reinterpret an Axmol object as a RobTop object. The caller remains responsible for proving original-object identity and lifetime before supplying the byte span.

A dedicated test covers decoded values, all six state flags, null input, truncated input, and preservation of the output on failure. The test is registered in `Core/CMakeLists.txt`.

## Exact PlayerObject game-event forwarding port

The ARM64 body of `PlayerObject::gameEventTriggered(int,int)` is a small, fully recovered forwarding routine:

- Reads `GJBaseGameLayer*` from original PlayerObject offset `0x0c18`.
- Returns without forwarding when that pointer is null.
- Reads the 32-bit player-mode argument from offset `0x0384`.
- Forwards the two event arguments and player mode to `GJBaseGameLayer::gameEventTriggered`.

`EngineAdapter/Gd22081PlayerObjectGameEventBridge.h` now implements this exact bounded forwarding decision and exposes a callback boundary for the original game-layer operation. Its tests cover the forwarded values, null-layer no-op, missing callback, and truncated object bytes.

The original target method is independently identified in the ELF symbol table as `GJBaseGameLayer::gameEventTriggered(GJGameEvent, int, int)`, ELF VA `0x00889614`, size `1360` bytes. The bridge records this address/size as audit metadata and does not invoke it directly.

Further ARM64 inspection recovered `getEventKey(int,int)` at ELF VA `0x00864434`: it computes the 32-bit key `secondary * 10000 + playerMode`. The event method indexes its event maps with `(event, key)`, iterates the matching `EventTriggerInstance` vector, invokes a virtual callback through the game-layer vtable at byte offset `0x4d8`, and, when the third argument is nonzero, recursively dispatches the same event/secondary pair with mode zero. The key arithmetic is now ported as `makeOriginalGameEventKey` with defined 32-bit wrap semantics and compile-time tests.

The base-class target at vtable byte offset `0x4d8` is now identified from the relocated `GJBaseGameLayer` vtable: `GJBaseGameLayer::toggleGroupTriggered(int, bool, vector<int> const&, int, int)`, ELF VA `0x0085d5a4`, size `108` bytes. Its base implementation calls `toggleGroup(int,bool)` (ELF VA `0x0085d490`, size `276` bytes) and conditionally redispatches through the same virtual slot when its boolean argument is true. This identifies the base target but does not resolve subclass overrides or the original GameObject group/effect-manager ownership model.

The event maps and `EventTriggerInstance` ownership still must be reconstructed before this routine can be considered live.

This is a completed routine-level port, not yet a live gameplay hook: the callback still needs a compatible implementation for the original `GJBaseGameLayer` receiver and method behavior. It must not be wired to an Axmol node or guessed vtable slot.
