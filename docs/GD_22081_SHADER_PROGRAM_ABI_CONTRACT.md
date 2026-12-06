# Geometry Dash 2.2081 shader/program ABI contract

Status: **audited contract only**. This document does not claim shader compilation,
program linking, Vulkan pipeline creation, or original-binary redirection is
implemented.

## Exact import surface

The original ARM64 GLES import manifest classifies exactly 14 symbols as
shader/program operations:

- Shader objects: `glCreateShader`, `glShaderSource`, `glCompileShader`,
  `glGetShaderiv`, `glGetShaderInfoLog`, `glGetShaderSource`,
  `glDeleteShader`.
- Program objects: `glCreateProgram`, `glAttachShader`,
  `glBindAttribLocation` is separately classified as vertex-input state,
  `glLinkProgram`, `glGetProgramiv`, `glGetProgramInfoLog`,
  `glUseProgram`, `glDeleteProgram`.

The manifest test checks the 14 shader/program entries and their classification.
It is an inventory guard, not proof of runtime coverage.

## Required object model

1. Shader and program numeric names occupy distinct GL namespaces. Reusing the
   same integer in both namespaces must remain legal.
2. A shader record must retain its original shader type, exact concatenated
   source bytes, compile status, and info log. `glGetShaderSource` must return
   the stored source according to GLES buffer/length rules, not regenerated
   translated source.
3. Compilation must produce a Vulkan-consumable SPIR-V module or a durable
   compile failure and info log. A successful no-op compile is forbidden.
4. Program records must track attached shader references, pre-link attribute
   bindings, link status/log, reflected active attributes/uniforms, and the
   executable pipeline-layout interface.
5. Attribute bindings are applied before link and must feed the Vulkan vertex
   input mapping. The GL attribute index is not interchangeable with a Vulkan
   location unless the translator/linker explicitly preserves it.
6. Uniform locations are program-specific opaque handles. The implementation
   must reflect names/types/array sizes, preserve GLES location lookup rules,
   and route uniform writes to the currently bound linked program.
7. Deleting an attached shader marks it for deletion; its compiled module and
   metadata remain alive while attached to a program, then release after it is
   detached or the owning program is deleted. Program deletion must clear the
   current-program binding when applicable.
8. A relink invalidates old uniform locations and executable state. Failed
   compile/link status and info logs must be observable through the matching
   `glGet*iv` and `glGet*InfoLog` calls.

## Translation requirements

The likely GLES2 shader dialect must be verified from the original binary's
captured shader sources before selecting a translator. The implementation must
explicitly handle the actual source version and extensions used, including
precision qualifiers, attribute/varying interfaces, fragment outputs,
texture built-ins, and supported GLSL ES extensions.

The translated modules must target Vulkan 1.1 SPIR-V and be validated before
pipeline creation. The build must pin the translator/compiler version and
include it in Android ARM64 packaging; a host-only shader compiler is not
sufficient. Do not assume Axmol's offline HLSL-to-SPIR-V shader compiler is a
runtime GLSL ES translator.

## Vulkan pipeline boundary

A linked GL program is not itself a Vulkan pipeline. Pipeline creation also
depends on render-pass compatibility, attachment formats/sample count, vertex
input state, blend/depth/stencil/raster state, and descriptor layouts. Keep
program linking/reflection separate from graphics-pipeline caching so the
same linked program can be used with multiple compatible render targets and
raster states.

## Blocking evidence before implementation

- Capture and classify every original shader source and extension directive.
- Confirm whether Geometry Dash uses GLSL ES 1.00, 3.00, or mixed sources.
- Select and pin a runtime-capable GLSL ES-to-SPIR-V translator that supports
  the observed dialect on Android ARM64.
- Verify compile/link logs, attribute reflection, uniform reflection, deletion
  lifetime, and relink invalidation with conformance tests.
- Only then connect shader/program commands to the Vulkan executor. Until that
  work exists, these commands must continue to fail explicitly rather than
  being silently accepted or forwarded to GLES.

## Safety boundary

The original Geometry Dash library remains the owner of gameplay logic,
physics, collisions, and update sequencing. This shader/program work changes
only the graphics ABI compatibility layer. The original GLES dependency must
not be removed until every import is resolved and the original library is
loaded and rendered end-to-end on target hardware.
