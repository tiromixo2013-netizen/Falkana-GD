# Falkana KTX2 + Basis Universal texture path

Status: integration specification for the next implementation/build gate. The current renderer already probes ASTC/ETC2 support and selects prebuilt ASTC 6x6, ETC2 RGBA8, then RGBA8 assets. This document does not claim that KTX2 decoding or Basis transcoding is already wired into the runtime.

## Goal

Add a single optional KTX2 asset path for Falkana-owned texture assets without changing Geometry Dash's original Cocos2d-x asset formats, sprite identifiers, atlas layout, draw order, or gameplay code.

KTX2 is the container. Basis Universal is the supercompressed texture payload/transcoding technology. The KTX2 reader must validate the container and metadata; BasisU's KTX2 transcoder handles ETC1S/UASTC payloads and emits a GPU-appropriate texture representation.

## Runtime selection

At device startup, query actual sampled-image and transfer-destination support for each candidate VkFormat. Do not infer support from the Android version, GPU marketing name, or a generic ASTC/ETC2 boolean.

Preferred transcode targets:
1. ASTC 6x6 LDR (including alpha) only when the exact Vulkan format features are supported.
2. ETC2 RGBA8 when exact format support is present.
3. RGBA32 as the universally safe fallback.

Keep sRGB and linear variants distinct. Preserve alpha, mip levels, face/layer counts, image dimensions, and KTX2 orientation metadata. Reject malformed headers, invalid level-index ranges, unsupported supercompression schemes, integer overflows, and decompression/transcode output-size mismatches. Do not upload partially validated data.

## Upload/lifetime path

- Parse and transcode on a bounded worker queue; never block the render thread on large assets.
- Use a per-device, per-format cache key containing source identity/hash, target VkFormat, mip policy and color-space mode.
- Upload through Falkana's existing Vulkan resource store/transfer path; use explicit image layout transitions and barriers.
- Retain staging memory until the upload fence completes. Reuse staging allocations only after GPU completion.
- Cache the resulting GPU image; do not transcode each frame or each draw.
- Keep original PNG/PVR and precompressed ASTC/ETC2 variants as fallback during rollout.
- On device loss, invalidate GPU handles while retaining source/cache metadata so assets can be recreated.

## Memory/performance policy

Basis transcoding is primarily a CPU-side decode/transcode step, not a magic GPU decompressor. Run it once per asset/device-format combination, optionally persist a disk cache where platform policy allows, and bound concurrent jobs and temporary buffers. Avoid retaining both full RGBA output and compressed upload buffers longer than necessary. Prefer direct-to-target compressed output when the transcoder and device format permit it; otherwise use RGBA32 fallback.

## Compatibility boundary

First enable KTX2 only for Falkana-owned test assets and the sandbox scene. Do not rewrite or replace Geometry Dash's shipped assets, do not change Cocos texture-cache semantics, and do not enable the KTX2 path for original GD atlases until pixel parity, alpha, filtering, mipmap, color-space and memory tests pass. The original game's GLES/EGL calls remain translated by ANGLE; Falkana remains the Vulkan resource/optimization layer.

## Required tests before enabling by default

- KTX2 header/level-index bounds and malformed-file tests.
- ETC1S and UASTC transcoding to ASTC, ETC2 and RGBA32 targets.
- Opaque and alpha textures; linear and sRGB textures.
- Mip-chain, array-layer and cube-face handling (or explicit safe rejection where not implemented).
- Pixel comparison against source PNG with documented tolerances.
- Exact Vulkan format-feature checks on Adreno 610 and Mali-G52.
- Upload barrier/fence lifetime tests and repeated load/unload tests.
- Peak CPU/RAM measurement on 4 GB devices; bounded worker concurrency.
- Fallback tests proving that absent/invalid KTX2 assets load the existing PNG/ASTC/ETC2 path.

## Rollout

1. Add Basis Universal KTX2 transcoder as a pinned, reproducible dependency and build only the transcoder needed by Android ARM64.
2. Implement a standalone KTX2 parser/validation wrapper and unit tests.
3. Implement target-format selection from actual Vulkan format capabilities.
4. Connect transcode output to Falkana's existing Vulkan image upload/resource cache.
5. Add sandbox KTX2 test assets and compare pixels/memory/performance.
6. Enable for Falkana-owned assets; keep original GD assets on the existing path until parity is proven.
