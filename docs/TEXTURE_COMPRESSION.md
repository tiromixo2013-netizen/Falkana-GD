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

The runtime probe currently reports the selected format. It does not transcode source
images or automatically rewrite the asset bundle yet. Texture assets must be authored
or built into matching GPU-compressed variants before the renderer can load them
without runtime decompression. RGBA8 remains the safe fallback.

No frame-buffer compression is implemented here: UBWC/AFBC remain GPU/driver-managed
memory-layout features, not an app-side image codec.
