# GLES-to-Vulkan translation slice: buffers and 2D textures

This branch adds semantic translators that convert selected GLES 2 API calls into Falkana-owned `GraphicsCommand` records. The commands are executed by the Axmol Vulkan resource executor; these translators do not call GLES and do not implement Geometry Dash gameplay.

## Implemented in this slice

### Buffer objects
- `glGenBuffers` / `glDeleteBuffers` name lifecycle
- `glBindBuffer` for ARRAY_BUFFER and ELEMENT_ARRAY_BUFFER
- `glBufferData` for STATIC_DRAW, DYNAMIC_DRAW and STREAM_DRAW
- `glBufferSubData` with range validation
- GLES error latching and retrieval
- Host regression test linked against the actual translator implementation

### Texture objects
- `glGenTextures` / `glDeleteTextures` name lifecycle
- `glBindTexture` logical TEXTURE_2D binding
- `glTexImage2D` for level-zero RGBA / UNSIGNED_BYTE storage
- Null pixel pointer allocates storage without an upload
- A 64 MiB upload cap and dimension/enum validation
- Vulkan executor decodes the bridge's private RGBA8 / READ / TEXTURE_2D descriptor tokens
- Host regression test linked against the actual translator implementation

Texture binding remains logical translator state at this stage; the draw-state translator must consume it when emitting draw commands. The current texture slice intentionally rejects other formats, nonzero mip levels, cube maps, texture subimages, sampler parameters, and mipmap generation rather than pretending they work.

## Not yet a complete GLES replacement

Not implemented or not wired end-to-end:
- exported GLES ABI thunks and interception/redirection of the original `libcocos2dcpp.so` imports
- texture subimage and sampler-state translation
- shader/program compile/link and uniform translation
- vertex attribute setup and draw arrays/elements
- framebuffer/renderbuffer and raster state
- viewport/scissor/clear, queries, and readback
- runtime parity testing inside Geometry Dash on Android

The original Geometry Dash library remains responsible for physics, collision, triggers, and gameplay update order. This rendering adapter is not a replacement gameplay engine.
