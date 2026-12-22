# GLSL ES to Axmol Vulkan shader archive bridge

Status: the ESSL-to-SPIR-V compiler and AXSLC archive writer are linked into the Android target. The latest Android CI for commit `effbdc4` is still running; no APK result is claimed for the current branch head. The runtime Axmol Program probe and original-game rendering are not yet verified.

Pinned Axmol revision: `e0e8181770ff914e54ae33be61dab2595430303c`.

## Runtime contract

The Android renderer is Vulkan-only. At the pinned Axmol revision, `GraphicsCore::initialize()` selects:

- shader language: `axslc::SHADER_LANG_SPIRV`
- shader profile: `100`
- shader IL profile: `100`

The Vulkan shader module reads the selected archive's `SC_CHUNK_STAG` / `SC_CHUNK_CODE` payload and passes its bytes to `vkCreateShaderModule`. Those bytes must be valid SPIR-V words (32-bit aligned and sized).

## Required AXSLC container

The pinned `axslc-spec.h` defines a packed archive:

1. `SC_CHUNK` fourcc (`AXSA`)
2. 32-bit total archive size
3. `sc_chunk`: ABI major/minor/patch and target count
4. one or more `sc_target_entry` records
5. target stage offset(s), each pointing at `SC_CHUNK_STAG`
6. stage chunk: `STAG` fourcc, stage chunk size, stage fourcc (`VERT`, `FRAG`, or `COMP`)
7. `CODE` fourcc, 32-bit byte length, SPIR-V payload
8. `REFL` fourcc, 32-bit reflection payload size, reflection header and arrays

Use ABI major `4` (`SC_ABI_MAJOR`). The target entry for this Vulkan backend must use language `SHADER_LANG_SPIRV` and profile `100`. The target entry offset is the absolute offset from the beginning of the archive to the stage chunk.

## Reflection layout Axmol actually consumes

`Program::parseStageReflection` requires a `REFL` chunk after the code chunk. It reads these arrays in this exact order:

1. `sc_chunk_refl` header
2. `sc_refl_input[num_inputs]`
3. `sc_refl_ub[num_uniform_buffers]`, immediately followed by each block's `sc_refl_ub_member[num_members]`
4. `sc_refl_texture[num_textures]`
5. `sc_refl_sampler[num_samplers]`
6. `sc_refl_texture[num_storage_images]`
7. `sc_refl_buffer[num_storage_buffers]`

The `REFL` size is the byte count of the reflection header plus all arrays and nested uniform members. All structures are packed as specified by Axmol's `axslc-spec.h`; do not serialize compiler-native structs or assume default alignment.

Important runtime semantics:

- Vertex inputs need both a source name and a semantic string, plus location, semantic index, and Axmol `SCType`.
- Uniform blocks need block name, binding, byte size, array size, member count, then each member's name, byte offset, byte size, array size, and `SCType`.
- Textures need name, binding, descriptor set, image dimension, flags, count, and sampler reference.
- Samplers need name, binding, space, count, preset index, flags, and reserved byte. Axmol resolves sampler names through `SamplerRegistry`; a missing registration makes the Program invalid.
- Storage images and buffers must be represented accurately if emitted; do not silently omit active shader resources.

## Intended compiler pipeline

`GLSL ES source -> glslang -> SPIR-V -> SPIRV-Tools validation -> SPIRV-Reflect -> AXSLC archive writer -> Axmol Program -> Vulkan pipeline`.

SPIRV-Cross is optional and is not on the required direct-to-SPIR-V path. Do not convert SPIR-V to HLSL unless a demonstrated compatibility issue requires it.

## Implemented compiler and archive layers

- `Gd22081EsslToSpirv.cpp/.h` compiles Vulkan-compatible ESSL (minimum `#version 310 es`) using glslang, validates the emitted module for Vulkan 1.1 using SPIRV-Tools, reflects its resources, and now invokes the archive writer so the result includes a complete AXSLC byte buffer.
- The reflection adapter currently maps vertex inputs, uniform blocks and members, combined/sampled images, storage images, and storage buffers. It maps common Geometry Dash attribute names (`a_position`, `a_color`, `a_texCoord`) to Axmol semantics.
- Deliberate current limits: descriptor set 0 only; supported SCType values are 32-bit float/int scalar-vectors, 16-bit float scalar-vectors, and float mat3/mat4; runtime/specialization-sized arrays, separate sampler descriptors, unsupported descriptor classes, oversized names, and unrepresentable types fail closed instead of producing guessed metadata.
- `Gd22081SpirvAxslcWriter.cpp/.h` serializes one SPIR-V stage into the pinned Axmol ABI 4 AXSLC archive, with packed-structure size assertions and checked sizes/counts.
- The Android CMake target fetches pinned Khronos sources: glslang 16.6.0, SPIRV-Tools v2026.5, SPIRV-Headers commit `fb1379425b16e58dcbdda7be0f8604a7f5cdce78`, and SPIRV-Reflect commit `add6af02277f4dbe88319e90612cdc1721bf9815`.
- The current Android CI completed native compilation, APK packaging, original-resource verification, Vulkan-only ELF/APK boundary verification, and artifact upload successfully.

The reflection adapter now emits Axmol's `SCType`, UBO member records, texture/storage resource records, and common vertex semantics for the supported subset. It has not yet been proven against Axmol's runtime `Program` parser and Vulkan pipeline. The legacy Geometry Dash ESSL 100 shaders are explicitly rejected until the GLES 2.0 source compatibility rewrite is implemented.

## Required implementation gates

- Validate GLSL ES version/profile and stage before compilation.
- Preserve defines, precision qualifiers, and source strings supplied through the original GLES ABI.
- Compile vertex and fragment stages separately and surface the compiler log through the GLES shader/program status APIs.
- Validate SPIR-V and reject malformed, unsupported, or mismatched stage modules.
- Expand reflection support for the actual original shader inventory, including nonzero descriptor sets, separate sampler conventions, additional SCType/resource forms, and any original shader semantics not covered by the current subset.
- Build an archive with checked offsets, lengths, alignment, and total size.
- Unit-test archive parsing and reflection against Axmol's own `Program` parser.
- Android Vulkan smoke test: create a Program from a known GLSL ES pair, verify `Program::isValid()`, create a graphics pipeline, and render a known output.
- Only after these pass, route original `glShaderSource`, `glCompileShader`, `glAttachShader`, and `glLinkProgram` calls through this bridge.

## Explicit non-claims

This document does not claim legacy Geometry Dash shaders are converted, original GLES shader calls are redirected, or the original game renders through Vulkan. The existing `axslcc` HLSL build path remains for Falkana's own HLSL shaders; it is not a GLSL ES runtime translator.


## Legacy ESSL source rewrite (current scope)

A conservative source rewrite now attempts to adapt ESSL 100/300 to the Vulkan GLSL ES 3.10 input expected by glslang:
- rewrites the version directive to `#version 310 es`;
- maps vertex `attribute` to `in`;
- maps `varying` to `out` in vertex shaders and `in` in fragment shaders;
- maps `texture2D` / `textureCube` to `texture`;
- maps fragment `gl_FragColor` to an explicit location-0 output.

This is only a compatibility baseline, not full ESSL 100/300 support. In particular, `gl_FragData` is rejected, and legacy extension behavior, precision/precision-loss cases, attribute binding semantics, cross-stage varying matching, built-in differences, and complete program link semantics still require implementation and tests. Do not treat the rewriter as proof that arbitrary original Geometry Dash shaders compile.
