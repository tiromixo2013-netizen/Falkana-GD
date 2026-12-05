# Geometry Dash 2.2081 ARM64 ELF findings

Source: the previously verified Android APK used by the native-analysis workflow.
That workflow validates the APK SHA-256 as
`51a49f68c7b241031ee66c00121d9c2f8feb74ac583f12d4b5006c47b31947b0`
before extracting its ARM64 libraries.

## Measured `libcocos2dcpp.so` facts

| Item | Observed |
|---|---:|
| ELF class / machine | ELF64 / AArch64 |
| SONAME | `libcocos2dcpp.so` |
| `DT_NEEDED` entries | 8 |
| `libGLESv2.so` dependency | Present |
| `libfmod.so` dependency | Present |
| Other dependencies | `liblog.so`, `libz.so`, `libdl.so`, `libstdc++.so`, `libm.so`, `libc.so` |
| Undefined dynamic symbols | 421 |
| Defined dynamic symbols | 26,692 |
| Undefined GLES function imports | 84 |
| Undefined EGL function imports | 0 |
| Defined Cocos2d namespace symbols | 8,212 |
| `.rela.plt` relocations | 415 |
| `.rela.dyn` relocations | 129,595 |

The dynamic symbol table includes Cocos2d classes and symbols such as
`cocos2d::CCDirector`, `cocos2d::CCNode`, `cocos2d::CCSprite`,
`cocos2d::CCTexture2D`, and their associated type/vtable symbols.

## What this proves

1. The game library has no separate Cocos engine shared-library dependency in
   its `DT_NEEDED` list. The Cocos implementation is bundled into the same
   `libcocos2dcpp.so` as Geometry Dash's game code (rather than being supplied
   as a standalone `libcocos2d.so` dependency).
2. The native library directly imports 84 GLES entry points from
   `libGLESv2.so`. These calls need a Vulkan-backed GLES compatibility path if
   the game binary is retained and Falkana's Android renderer is Vulkan-only.
3. There are 8,212 Cocos2d namespace dynamic symbols, but this does not mean all
   internal calls pass through the dynamic linker. Many calls can be direct
   branches, locally bound references, inlined code, or vtable dispatch.
4. No EGL entry point is directly imported by this native ELF. That does not
   remove the need to handle Android's Java/EGL surface and lifecycle contract;
   it only describes this ELF's undefined dynamic symbols.

## Consequence for engine replacement

A second shared library loaded with `dlopen` is not, by itself, an engine
replacement. Nor is replacing the `libGLESv2.so` dependency enough: that only
addresses the graphics API boundary, not the Cocos object/runtime services.

The practical path is progressive replacement while preserving the game code:

1. Build a complete export/import and relocation map for the Cocos namespaces
   and the 84 GLES imports.
2. Recover and validate the ABI of the first required Cocos classes:
   object/refcount base, node lifecycle, director/scene scheduler, textures,
   renderer commands, and callbacks. Include sizes, field offsets, vtable
   slots, calling conventions, and ownership rules.
3. For each subsystem, choose the verified redirection point: dynamic symbol
   relocation, vtable slot, or a carefully validated function-entry trampoline.
   Keep the original implementation as fallback until the Falkana replacement
   passes parity tests.
4. Route the GLES import boundary through a Vulkan-backed compatibility
   implementation, including shader translation, buffer/texture state,
   framebuffer behavior, synchronization, and Android surface lifecycle.
5. Expand subsystem by subsystem. Do not claim the old Cocos runtime has been
   removed while unredirected Cocos code remains active.

## Scope of this report

These are static ELF observations. They do not identify every class layout,
prove a specific callsite can be safely interposed, implement a Vulkan-backed
GLES translator, or demonstrate successful runtime execution on the M14.
The original game logic must remain authoritative throughout the replacement.
