# Falkana Android texture compression

Android uses one compressed texture asset format: **ASTC LDR 6x6**.

At graphics-device initialization, Falkana asks the active Axmol RHI whether the exact ASTC 6x6 Vulkan sampled-image format is supported. It does not infer support from the Vulkan API version or GPU marketing name.

Selection and loading:
1. Load the prebuilt `.astc.pvr` asset when ASTC 6x6 is supported and the file is present.
2. Otherwise load the PNG source asset and upload it through the uncompressed path.

ETC2 and other legacy compressed variants are intentionally removed from Android asset selection. This keeps one compressed format and prevents selecting formats outside the validated Android path.

The pinned Axmol image loader supports PVR v3 ASTC data. The full Geometry Dash asset pack still needs conversion into ASTC 6x6 PVR variants; until that conversion is complete, PNG remains the safe source fallback.

Important: the current native Vulkan bridge upload ABI is still RGBA8. This policy does not claim direct ASTC block upload to Vulkan. Direct compressed-image upload needs a separate Vulkan path with exact device-format checks.
