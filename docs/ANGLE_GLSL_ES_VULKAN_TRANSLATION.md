# ANGLE translator build and integration status

## Selected implementation

ANGLE's public shader translator supports GLES2 input and a Vulkan SPIR-V
output mode (SH_GLES2_SPEC and SH_SPIRV_VULKAN_OUTPUT). Its documented
translator library is built with the GN target translator; the command-line
sample is angle_shader_translator.

The reproducible build experiment pins ANGLE revision
0d3537c224c7df5b90a2cf77678eb0987b6b7a30.

## Build experiment

The dedicated workflow builds:
- a Linux host translator and runs actual GLES2 vertex/fragment smoke inputs
  through its Vulkan SPIR-V output mode;
- the Android ARM64 translator target and static translator archive, with
  Vulkan translation enabled.

This is deliberately separate from Falkana's Android app build. It prevents
ANGLE's Chromium GN/depot_tools dependency graph from being hidden inside
Falkana's CMake FetchContent configuration.

## Integration design correction

For this translator revision, the direct translator output mode is SPIR-V.
Do not force an intermediate Vulkan-GLSL + glslang path if the selected
translator configuration can emit SPIR-V directly. Program linking still
requires a separate compatibility layer for cross-stage interfaces,
attribute/uniform reflection, resource binding assignment and GLES-visible
link status/log semantics.

## Remaining acceptance gates

1. Successful pinned host translator build and smoke shader compilation.
2. Successful Android ARM64 translator archive build and ELF/archive inspection.
3. Compile all recovered Geometry Dash shader candidates, with stage assignment
   checked against runtime glShaderSource captures rather than heuristic
   ELF string classification alone.
4. Verify SPIR-V modules with SPIRV-Tools and the Vulkan 1.1 target environment.
5. Implement and test program link/reflection and GLES ABI behavior.
6. Integrate the translator into the original library import path and verify
   actual Vulkan pipeline creation on the target devices.

No app runtime or original game rendering is claimed by this build experiment.
