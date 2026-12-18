# Geometry Dash 2.2081 — Cocos texture upload audit

Date: 2026-12-18

## Source identity

This audit uses the same original ARM64 retail Geometry Dash 2.2081
`libcocos2dcpp.so` documented in
[`GD22081_EXACT_COCOS_DRAWSCENE_AUDIT.md`](GD22081_EXACT_COCOS_DRAWSCENE_AUDIT.md).

## Confirmed upload entry point

ELF symbols:

| Function | ELF VA | Size |
|---|---:|---:|
| `CCTexture2D::initWithData(void const*, CCTexture2DPixelFormat, unsigned int, unsigned int, CCSize const&)` | `0x00b31904` | 636 bytes |
| `CCTexture2D::initWithImage(CCImage*)` | `0x00b32804` | 112 bytes |
| `CCTexture2D::initWithPVRFile(char const*)` | `0x00b313c8` | 248 bytes |
| `CCTexture2D::initWithETCFile(char const*)` | `0x00b314c0` | 240 bytes |
| `CCTexture2D::initWithString(char const*, _ccFontDefinition*)` | `0x00b32874` | 588 bytes |
| `CCTexture2D::releaseData(void*)` | `0x00b31154` | 8 bytes |
| `CCTexture2D::keepData(void*, unsigned int)` | `0x00b3115c` | 8 bytes |

The retail `initWithData()` body receives the source pixel pointer, pixel
format, width, height and content size. It computes row alignment, binds or
creates the GLES texture, selects the GL external format/type for the
supported Cocos pixel formats, and calls `glTexImage2D()` with the original
source pointer. It then records texture metadata and configures the texture's
shader program.

This provides a well-defined CPU-side capture point: a Geode hook around
`CCTexture2D::initWithData()` can copy the input bytes synchronously before
the original function uploads them. The copy must use the exact pixel-format
and row-alignment rules used by the retail function; width × height × 4 is
not valid for every format.

## Confirmed object metadata

Within the same retail `CCTexture2D` implementation:

- width is stored at object offset `0x40`;
- height is stored at `0x44`;
- GLES texture name is stored at `0x48`;
- pixel format is stored at `0x3c`;
- content-size scale values are stored at `0x4c` and `0x50`;
- premultiplied-alpha and mipmap-related flags are stored at `0x5c` and
  `0x5d`.

These fields are useful for correlating the upload record with live sprites,
but the GLES texture name itself is not a Vulkan image and must never be
passed to Vulkan as if it were one.

## Important separate paths

The texture upload audit also identifies paths that a capture system must
not silently miss:

- PVR uses `CCTexturePVR::initWithContentsOfFile()`.
- ETC uses `CCTextureETC::initWithFile()`.
- Text textures use the `CCTexture2D::initWithString()` overloads.
- `releaseData()` calls `free()` on its pointer.
- `keepData()` simply returns the pointer unchanged.

Therefore hooking only `CCTexture2D::initWithData()` is sufficient to prove
and capture the uncompressed upload path, but is not a complete texture
inventory. PVR, ETC, generated text, mipmaps and later texture updates require
their own explicit handling and validation.

## Renderer implementation consequence

The first Vulkan sprite renderer can use a stable texture registry populated
from copied upload records. Each record should retain dimensions, exact pixel
format, row pitch/alignment, alpha semantics and a stable Cocos texture
identity. Upload into Vulkan-owned images on the render thread, with explicit
staging-buffer lifetime and synchronization. Do not retain the transient
Cocos input pointer or issue Vulkan work from inside the Cocos upload hook.

This audit establishes a candidate interception point and the original
upload semantics. It does not implement the hook, Vulkan image registry,
texture staging, or any presentation handoff. The original GLES renderer
remains authoritative until the Vulkan path is complete and compared.
