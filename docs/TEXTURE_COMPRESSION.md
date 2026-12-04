# Falkana texture compression path

Falkana asks the active Axmol RHI for actual device format support after the graphics
device is created. It does not infer ASTC support from the Vulkan API version.

Selection order:
1. ASTC LDR 6x6 when the active backend reports that exact format.
2. ETC2 RGBA8 when ASTC 6x6 is unavailable and ETC2 RGBA8 is supported.
3. RGBA8 otherwise.

The pinned Axmol Vulkan backend originally queried ASTC 4x4 but did not implement
the ETC2 feature case. The CMake patch in `cmake/PatchAxmolVulkanTextureFeatures.cmake`
adds a Vulkan sampled-image format-properties query for ETC2 RGBA8 and aligns the
ASTC probe to ASTC 6x6. GLES continues to use Axmol's native feature detection.

The runtime probe reports the selected format, and `TextureAssetVariantResolver` maps an
asset base path to a prebuilt variant: `.astc.pvr`, `.etc2.pvr`, or `.png`. Axmol's pinned
Image loader supports PVR v3 ASTC/ETC2 data and KTX v1; it does not provide a KTX2 loader
in this pinned revision. PVR v3 is therefore the current compressed-asset container.
The resolver is ready, but the full Geometry Dash asset pack has not yet been converted
into these variants. RGBA8/PNG remains the safe fallback.

No frame-buffer compression is implemented here: UBWC/AFBC remain GPU/driver-managed
memory-layout features, not an app-side image codec.
