# Original Geometry Dash binary compatibility: first implementation gate

## Architectural decision

Falkana replaces the old Cocos2d-x engine/runtime underneath the original game library. The original `libcocos2dcpp.so` remains the authoritative owner of Geometry Dash gameplay logic, physics, collision decisions, object behavior, and update sequencing.

This is **not** a source port of RobTop's game logic into Falkana. It is also not achieved by renaming Cocos classes to Axmol classes.

## Current repository reality

- `EngineAdapter/Cocos2dSourceCompat.h` is a source-level convenience facade over Axmol types.
- It does not preserve Cocos2d-x binary object layouts, vtables, RTTI, allocator/refcount rules, callback ABI, symbol names, or JNI registration.
- Therefore it must not be described as a working binary compatibility layer for `libcocos2dcpp.so`.
- Android Falkana is configured Vulkan-only. The original library's GLES/EGL imports are a separate graphics ABI boundary; they cannot be satisfied by the source facade.

## Required order of work

1. Inventory the exact ARM64 original library: ELF class/machine, SONAME, DT_NEEDED, undefined and exported dynamic symbols, JNI entry/registration, C++ ABI symbols, GLES/EGL imports, and asset/native-window dependencies.
2. Resolve every DT_NEEDED dependency and determine which Cocos2d-x symbols are provided by the game library versus separate shared objects.
3. Map imported Cocos APIs to binary contracts: exact symbol spelling/version, calling convention, class size/alignment, base layout, vtable slots, RTTI, ownership/refcount, allocator pairing, and callback lifetime.
4. Define a narrow, testable compatibility boundary. Do not create blanket no-op symbol stubs; unresolved calls must fail loudly with a symbol name.
5. Handle graphics explicitly. Either implement the required GLES entry-point translation to Vulkan or use a vetted GLES-on-Vulkan translation runtime. Vulkan-only means the renderer backend is Vulkan; it does not make GLES calls disappear. The chosen translator must be packaged and tested, or the original library cannot render.
6. Load and initialize the original library only after its loader dependencies and JNI contract are satisfied. Then run original game callbacks against Falkana adapters.
7. Keep the old runtime available behind a development switch until binary, physics, rendering, lifecycle, and device tests pass. Remove it only after parity evidence.

## First tool

`tools/inspect_gd_binary.sh` accepts either the original `libcocos2dcpp.so` or the Geometry Dash APK. It prints the ELF dependencies and symbol surfaces needed for the compatibility inventory. Prefer Android NDK LLVM tools.

Example:

```sh
./tools/inspect_gd_binary.sh GeometryDash.apk > gd22-arm64-abi-inventory.txt
```

The APK must contain `lib/arm64-v8a/libcocos2dcpp.so`. If it does not, extract the correct ARM64 library first and pass its path.

## Acceptance criteria (not yet met)

- Every required dynamic import resolves to a real implementation with a matching ABI.
- No Cocos object is allocated by one runtime and freed by an incompatible allocator.
- Vtable dispatch and callbacks are validated against the original binary.
- Original GLES/EGL calls reach a tested Vulkan translation path, or an equivalent fully tested implementation.
- The original game library initializes and runs an unmodified level on target ARM64 hardware.
- Original physics/update behavior is compared against the unmodified game; no parity claim is made from the sandbox simulation.

## Status

**Inventory tooling added; binary inventory not yet run.** The original APK/shared library is not part of this repository branch, so no exact symbol list or compatibility coverage is claimed yet. Vulkan device creation on the target phone also remains a separate release gate.
