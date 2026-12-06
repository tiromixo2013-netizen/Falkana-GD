# GLES vertex input to Axmol VertexLayout resolution

This adapter is the next boundary after the GLES vertex-input state capture.

## What it does

- Resolves active Axmol program inputs by reflected GLES attribute location.
- Requires each active shader input to have a configured, enabled GLES array.
- Resolves the array's captured VBO name, component format, normalization, stride, and byte offset.
- Produces an Axmol `VertexLayoutDesc` and the one VBO name to bind.
- Fails closed for client-memory arrays, unsupported formats, missing active arrays, and invalid offsets.

## Pinned Axmol limitation

At commit `e0e8181770ff914e54ae33be61dab2595430303c`, `VertexLayoutDesc` stores one per-vertex stride and its `InputBindingDesc` has no per-attribute vertex-buffer binding index. The Vulkan implementation binds one vertex buffer (plus a separate instance buffer). Therefore this adapter only accepts active attributes that share one VBO and one effective stride.

The GLES API allows attributes to reference different VBOs and independent strides. Those cases require a separate staging/interleaving path or an Axmol RHI multi-binding extension; they are intentionally rejected here rather than rendered incorrectly.

## Format coverage

Currently representable:
- `GL_FLOAT` with 1–4 components.
- `GL_UNSIGNED_BYTE` with 4 components.
- `GL_UNSIGNED_SHORT` with 2 or 4 components.

Signed byte/short, other packed formats, unsupported component counts, client arrays, generic constant attributes, and multi-VBO layouts remain unsupported.

## Not yet connected

This resolver does not create or bind a Vulkan graphics pipeline, issue draw commands, redirect original ELF imports, or launch the original Geometry Dash library. It only resolves a validated Axmol vertex-layout descriptor and VBO identity for the next integration slice.
