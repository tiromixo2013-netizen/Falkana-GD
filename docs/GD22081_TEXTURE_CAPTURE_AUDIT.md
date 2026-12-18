# Geometry Dash 2.2081 — texture capture audit

Date: 2026-12-18

## Exact target ABI

The Geode bindings repository contains a dedicated bindings/2.2081/Cocos2d.bro definition for cocos2d::CCTexture2D. It declares the Android/Windows method:

    bool initWithData(void const* data, cocos2d::CCTexture2DPixelFormat pixelFormat, unsigned int pixelsWide, unsigned int pixelsHigh, cocos2d::CCSize const& contentSize);

The same class definition separately declares initWithImage(CCImage*), initWithETCFile(char const*), initWithPVRFile(char const*), initPremultipliedATextureWithImage(CCImage*, unsigned int, unsigned int), and bitsPerPixelForFormat(CCTexture2DPixelFormat).

This confirms the five-argument hook signature currently used by the Geode mod. It also confirms that initWithData is not a complete texture-ingestion solution: ETC and PVR file loaders are separate entry points, and image-based paths also exist.

Reference: https://github.com/geode-sdk/bindings/blob/main/bindings/2.2081/Cocos2d.bro

## Current implementation in Falkana-GD

1. CCSprite::draw() records the GLES texture name and pixel dimensions when a sprite is drawn.
2. CCTexture2D::initWithData() forwards the original arguments unchanged, records the resulting texture name, pixel dimensions, pixel-format enum and bitsPerPixelForFormat(pixelFormat) metadata.

Both observers preserve the original GLES renderer. The upload observer does not retain the source pointer, read GL texture memory, or change upload behavior.

## Why raw bytes are not copied yet

The initWithData ABI does not include an explicit byte-length parameter. Therefore, blindly copying width * height * bytesPerPixel is not safe for every format:

- packed formats require format-specific storage calculations;
- compressed formats may use block/minimum-footprint rules rather than a simple linear pixel count;
- row alignment and source layout must match the retail implementation;
- a data pointer is only safe to consume synchronously while the original call is active;
- texture replacement, GL-name reuse and context loss require generation/lifetime tracking.

The bpp helper is useful metadata, but it is not by itself proof of the exact source byte count for every format. Do not infer a copy length from it until the format enum values and the exact 2.2081 ARM64 implementation have been cross-checked.

## Safe next implementation boundary

1. Map the actual 2.2081 pixel-format enum values and the retail bitsPerPixelForFormat implementation.
2. Disassemble the exact retail initWithData implementation and record its per-format upload branches, row/stride assumptions and compressed-format handling.
3. Add a checked byte-size calculator that supports only formats whose source footprint is proven. Reject unsupported formats without copying.
4. Copy supported source bytes synchronously into a bounded staging pool before forwarding/returning from the hook; enforce per-texture and global byte budgets.
5. Add separate observation hooks for ETC, PVR and image-backed paths. Do not treat their encoded file bytes as decoded RGBA pixels.
6. Associate each captured payload with a stable texture-generation key, not only a recyclable GLES texture name.
7. Upload captured payloads into Vulkan images on the Vulkan-owning thread, then compare an offscreen Vulkan Sprite pass against the original GLES frame.

## Current status and exclusions

- Texture metadata observation: implemented in source.
- Raw pixel-byte capture: not implemented.
- ETC/PVR/image loader capture: not implemented.
- Vulkan texture upload and Sprite pipeline: not implemented.
- .geode build and target-device validation: not claimed.

The original Cocos/GLES path remains authoritative and active. No GLES takeover or Vulkan presentation handoff is authorized by this work.