# Geometry Dash 2.2081 ARM64 Native Recovery Evidence

## Recovered local evidence

The original ARM64 game library was recovered from the user's ChatGPT Library storage, not re-uploaded:

- File: `libcocos2dcpp.so`
- Size: 19,077,352 bytes
- SHA-256: `0926fc6ea6802128f057008b7840708c46765acb8df57d1968c966e41d72089d`
- ELF: ELF64, little-endian, AArch64, stripped
- Build ID: `ca621323d54c1d94f5f13a2778ce9c8baa31b9a8`
- Dynamic symbol table: 27,118 entries
- Dependencies include `libGLESv2.so`; this is analysis evidence only and must not be linked as Falkana's runtime engine.

A companion archive `gd2081-elf-rtti-vtable-evidence.zip` (2,733,307 bytes) was also recovered and unpacked. It contains prior ELF header, full/demangled dynamic symbols, relocations, RTTI/vtable symbols, .data.rel.ro and .rodata dumps.

## Confirmed native function bodies

The following are real defined ARM64 functions in that exact ELF. Addresses are ELF virtual addresses; sizes are bytes from `readelf -Ws`.

| Function | ELF VA | Size | Meaning |
|---|---:|---:|---|
| `PlayerObject::update(float)` | `0x0063f4d8` | 3324 | Full native body exists; it is not present as a definition in the community PlayerObject.cpp. |
| `PlayerObject::collidedWithObject(float, GameObject*, CCRect, bool)` | `0x006387c4` | 188 | Real wrapper body exists; copies CCRect, routes rotated-object case to `handleRotatedObjectCollision`, otherwise calls `collidedWithObjectInternal`. |
| `PlayerObject::collidedWithObjectInternal(float, GameObject*, CCRect, bool)` | `0x0062ea78` | 6768 | Native collision response body. |
| `PlayerObject::collidedWithSlopeInternal(float, GameObject*, bool)` | `0x006374a8` | 4332 | Native slope collision response body. |
| `GameObject::update(float)` | `0x00640284` | 4 | Native base implementation is a 4-byte body; do not replace with invented update logic. |
| `GameObject::hasBeenActivatedByPlayer(PlayerObject*)` | `0x006207e8` | 8 | Weak base implementation. |
| `EnhancedGameObject::hasBeenActivatedByPlayer(PlayerObject*)` | `0x00641c7c` | 92 | Derived override with real behavior. |
| `GJBaseGameLayer::collisionCheckObjects(...)` | `0x0088b734` | 4132 | Native object collision-check loop. |
| `GJBaseGameLayer::checkCollisions(PlayerObject*, float, bool)` | `0x00894970` | 3956 | Native player/object collision dispatcher. |
| `GJBaseGameLayer::update(float)` | `0x0089d808` | 4392 | Native game-layer update body. |

Important ABI discrepancy: the community header/source declares the four-argument `PlayerObject::collidedWithObject` overload with `cocos2d::CCRect&`, while the native ELF symbol demangles as `cocos2d::CCRect` by value. Do not treat the community declaration as the Android ABI contract. The ARM64 wrapper receives the rectangle in the AArch64 aggregate/value calling convention and copies it before dispatching.

## Direct disassembly checks performed

- `PlayerObject::update(float)` disassembled from `0x0063f4d8`; the native body is 3324 bytes according to the ELF symbol table.
- `PlayerObject::collidedWithObject(...)` disassembled from `0x006387c4`; the 188-byte wrapper body is present and calls the native internal collision routine at `0x0062ea78`.
- The wrapper branches to `handleRotatedObjectCollision` when the player is sideways; otherwise it calls `collidedWithObjectInternal`.
- `readelf -h`, `readelf -Ws`, `readelf -d`, and LLVM AArch64 disassembly were used against the recovered file.

## Integration implications for Falkana

1. The missing bodies in the community decompilation are recoverable from this exact native ELF. Do not leave `PlayerObject::update` or `PlayerObject::collidedWithObject` as stubs in the gameplay source path.
2. Recover their semantics from ARM64 control flow and referenced fields/calls. Preserve original argument passing, aggregate-return/value layout, vtable dispatch and object identity.
3. Do not call these native addresses directly in the Vulkan-only Falkana runtime: the original library contains Cocos implementation and imports GLES. Use the disassembly as a behavioral/ABI reference to restore source bodies and redirect Cocos-facing operations through the existing Axmol compatibility layer.
4. Do not assume every decompiled empty function is a bug. `GameObject::update(float)` is genuinely a 4-byte native base body in this ELF; derived classes may supply behavior.
5. Keep original RobTop gameplay objects separate from Axmol presentation shadow nodes. Never cast an original object to an Axmol node or link the original `libcocos2dcpp.so` into Falkana.
6. The companion evidence archive contains RTTI/vtable and relocation dumps; use it to verify virtual dispatch and object layouts before implementing any thunk.

## Status

This is a confirmed recovery of the original ARM64 analysis source and several exact native function bodies. It is **not** a claim that the recovered functions have already been ported, compiled into Falkana, or run under Vulkan. The next implementation work is to restore the decompiled source holes against these native bodies and route only their Cocos dependencies through the existing compatibility layer.
