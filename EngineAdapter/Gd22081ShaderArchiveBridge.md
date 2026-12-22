# GLSL ES to Axmol Vulkan shader archive bridge

Status: AXSLC archive writer implemented and added to the Android target; compiler invocation, SPIR-V reflection extraction/mapping, original GLES ABI routing, and end-to-end shader tests remain unimplemented.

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
6. stage chunk: `STAG` fourcc, stage chunk size, stage fourcc (`VERT` or `FRAG`)
7. `CODE` fourcc, 32-bit byte length, SPIR-V payload
8. `REFL` fourcc, 32-bit reflection payload size, reflection header and arrays

Use ABI major `4` (`SC_ABI_MAJOR`). The target entry for this Vulkan backend must use language `SHADER_LANG_SPIRV` and profile `100`. The target entry offset is the absolute offset from the beginning of the archive to the stage chunk.

## Reflection layout Axmol actually consumes

`Program::parseStageReflection` requires a `REFL` chunk after the code chunk. It reads these arrays in this exact order:

1. `sc_chunk_refl` header
2. `sc_refl_input[num_inputs]`
3. `sc_refl_uniformbuffer[num_uniform_buffers]`, immediately followed by each block's `sc_refl_uniformbuffer_member[num_members]`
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

## Implemented serialization layer\n\n`Gd22081SpirvAxslcWriter.h/.cpp` now serializes a single Vulkan SPIR-V stage archive using the pinned Axmol structures. It writes the ABI 4 header, one SPIR-V target entry (profile 100), stage/code chunks, and reflection arrays in Axmol's parser order. It validates stage type, SPIR-V byte length, count limits, and uniform-block member counts. The writer is included in the Android `Falkana` target. This code has not yet been compiled in CI or exercised by Axmol's parser; treat it as implementation pending build verification.\n\n## Required implementation gates

- Validate GLSL ES version/profile and stage before compilation.
- Preserve defines, precision qualifiers, and source strings supplied through the original GLES ABI.
- Compile vertex and fragment stages separately and surface the compiler log through the GLES shader/program status APIs.
- Validate SPIR-V and reject malformed, unsupported, or mismatched stage modules.
- Reflect and serialize all resources Axmol consumes, including uniform-block member offsets and sampler registrations.
- Build an archive with checked offsets, lengths, alignment, and total size.
- Unit-test archive parsing and reflection against Axmol's own `Program` parser.
- Android Vulkan smoke test: create a Program from a known GLSL ES pair, verify `Program::isValid()`, create a graphics pipeline, and render a known output.
- Only after these pass, route original `glShaderSource`, `glCompileShader`, `glAttachShader`, and `glLinkProgram` calls through this bridge.

## Explicit non-claims

This document does not claim the converter is implemented, original Geometry Dash shader calls are redirected, or the original game renders through Vulkan. The existing `axslcc` HLSL build path remains for Falkana's own HLSL shaders; it is not a GLSL ES runtime translator.
