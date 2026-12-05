# Falkana replacement of the Geometry Dash Cocos runtime

## Target architecture

The goal is to replace the old Cocos2d-x engine implementation with Falkana while
preserving Geometry Dash's original game code and behavior. This is not a port of
the game logic into a new simulation.

- The original Geometry Dash gameplay code remains authoritative.
- Falkana supplies the replacement engine/runtime services.
- A compatibility boundary preserves the binary contracts that the game code
  expects: exported symbols, calling conventions, class layout, vtables,
  object lifetime/refcounts, allocators, callbacks, threading, and renderer state.
- The Android renderer target remains Vulkan 1.1+.

## Important binary-format constraint

On Android, `libcocos2dcpp.so` may contain both game code and statically linked
Cocos2d-x implementation code. If so, simply loading a second Falkana library
does not replace the engine code inside that ELF. ELF symbol interposition may
also be insufficient when calls are locally bound, hidden, inlined, or resolved
through internal vtables.

Before choosing the replacement mechanism, inspect the actual shipped ARM64
binary and determine whether the Cocos implementation is:
1. dynamically imported from a separate shared object;
2. statically linked into `libcocos2dcpp.so`; or
3. split across multiple shared objects.

The viable integration mechanism depends on that result. Do not patch or strip
the original library until the dependency and symbol inventory is complete.

## First implementation: ABI inventory

Run the inventory tool against the exact Geometry Dash 2.2081 ARM64 library:

```sh
python3 tools/inspect_android_elf_abi.py /path/to/libcocos2dcpp.so > gd22081-abi.json
```

If Android NDK LLVM tools are installed but not on PATH:

```sh
python3 tools/inspect_android_elf_abi.py --readelf /path/to/llvm-readelf /path/to/libcocos2dcpp.so > gd22081-abi.json
```

The report records:
- ELF class, machine, and ABI header fields;
- `DT_NEEDED` dependencies and `DT_SONAME`;
- undefined dynamic imports and defined dynamic exports;
- grouped Cocos/AX, JNI, EGL, GLES, Vulkan, and C++ runtime symbol names.

Run the same tool recursively on every non-system `DT_NEEDED` dependency. The
full dependency closure matters; one library's import list is not the whole ABI.

## Replacement work sequence

1. **Binary inventory:** capture the exact APK version, ABI, ELF headers,
   dependencies, imports, exports, symbol visibility, and symbol versions.
2. **Engine boundary map:** identify which imported or internally linked Cocos
   subsystems are actually used by Geometry Dash. Map class layouts and vtables
   only from verified binary evidence.
3. **Replacement strategy decision:** choose a compatible shared runtime,
   relinkable game objects, or a controlled binary rewrite based on the actual
   ELF linkage. Do not assume that `dlopen` or `LD_PRELOAD` replaces internal
   C++ calls.
4. **ABI compatibility slice:** implement a small real subset (startup,
   allocator/refcount, scheduler, node lifecycle) with layout and behavior
   tests before expanding.
5. **Graphics compatibility:** inventory every GLES/EGL call path. A Vulkan-only
   Falkana renderer still needs a GLES-facing compatibility/translation layer
   if the original game code calls GLES. Do not silently route to Android's
   system GLES implementation or claim direct Vulkan compatibility.
6. **Parity gates:** compare startup, scene lifecycle, update ordering, physics,
   collision callbacks, rendering, audio, and teardown against the original
   game. Only remove the old engine implementation after the replacement passes.

## Current status and non-claims

This commit adds an ELF inspection utility only. It does not yet replace the
Cocos runtime, provide a complete Cocos ABI shim, translate GLES to Vulkan, or
prove Geometry Dash runs on Falkana. The earlier Vulkan device-creation failure
on the target phone also remains a separate release blocker.

No original game physics or gameplay behavior should be reimplemented as a
substitute for a missing engine ABI function. Unknown contracts must fail
closed or remain unimplemented until measured and tested.
