# ANGLE + glslang shader translation integration

## Decision

Use ANGLE as the GLSL ES frontend and glslang as the Vulkan GLSL-to-SPIR-V
compiler. Do not describe ANGLE's standalone translator output as SPIR-V.

ANGLE's documented Vulkan shader path is staged:
1. GLSL ES is translated to Vulkan-compatible GLSL with ANGLE-specific
   emulation/workarounds.
2. Program link resolves stage interfaces, resource bindings and locations.
3. At draw/pipeline creation time, the completed Vulkan GLSL is passed through
   glslang to produce SPIR-V and Vulkan shader modules.

References:
- ANGLE translator/build documentation:
  https://android.googlesource.com/platform/external/angle/+/refs/heads/main/doc/DevSetup.md
- ANGLE Vulkan shader-module compilation:
  https://chromium.googlesource.com/angle/angle/+/main/src/libANGLE/renderer/vulkan/doc/ShaderModuleCompilation.md
- ANGLE Android build notes (Chromium/depot_tools toolchain):
  https://github.com/komastudios/angle-translator/blob/stable/doc/DevSetupAndroid.md

## Android integration constraint

ANGLE Android builds are GN/Ninja-based and depend on the Chromium toolchain.
Do not add a casual FetchContent CMake clone and assume it will build as a
small standalone library. First build/pin the translator and required
dependencies in a dedicated Android ARM64 job, then import its produced static
libraries and generated headers into Falkana's CMake target.

The translator-only library target and Vulkan backend target are distinct
concerns. The exact ANGLE revision, GN args, exported symbols, static library
set, and transitive dependencies must be pinned from a reproducible successful
build before enabling the dependency in the app.

## Legacy GLSL ES 1.00 compatibility gate

The embedded Geometry Dash candidate corpus contains legacy constructs such
as `attribute`, `varying`, `gl_FragColor`, and `texture2D`. Every shader
must be tested as both its actual stage and its actual source; do not silently
upgrade language versions or rewrite source with regexes.

For each source:
- record original source bytes and stage;
- preserve compile diagnostics;
- preserve compile/link status and logs;
- resolve attribute/uniform reflection and cross-stage varying interfaces;
- perform link-time Vulkan binding/location assignment;
- compile final Vulkan GLSL to SPIR-V with Vulkan target environment;
- run SPIRV-Tools validation;
- create VkShaderModule and pipeline only after all preceding steps pass.

## Runtime ABI requirements

The original GLES-visible shader/program object names, delete-pending behavior,
attached shader lifetimes, relink invalidation, compile/link status/logs,
attribute and uniform locations, and current-program semantics remain part of
the compatibility layer. A translation cache key must include source bytes,
stage, translator revision/options, target Vulkan/SPIR-V environment, and
relevant link interface state.

## Failure policy

Unsupported syntax, extensions, precision behavior, built-ins, or reflection
must fail with a GLES-compatible error/status. Never return a successful
compile/link status for a placeholder, empty module, or no-op pipeline.
Keep the original GLES dependency until all required imports are implemented
and the original library load path is verified.

## Current scope of this branch

This branch adds only the explicit two-stage backend contract and this design
record. It does not vendor/build ANGLE, invoke glslang, emit SPIR-V, or connect
to the game's original glShaderSource/glCompileShader/glLinkProgram imports.
Those remain follow-up implementation/build gates.
