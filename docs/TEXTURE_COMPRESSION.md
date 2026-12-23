# Falkana texture compression path

Falkana emits one compressed asset variant: ASTC LDR 6x6 in a PVR v3 container.
The converter uses Arm ASTC Encoder 5.4.0 (Apache-2.0), the same codec used by the
existing ASTC Live Converter work. Source PNG/JPEG files remain intact as fallback assets.

## Build-time conversion

After verified Geometry Dash 2.2081 assets are staged, Android CI downloads the pinned
Linux x64 Arm ASTC Encoder release and runs:

```sh
python3 tools/convert_textures_to_astc.py --input-dir Content \
  --encoder "$ASTCENC_BIN" --block 6x6 --quality -fastest
```

Each source image is encoded with the ASTC sRGB LDR profile, validated against the ASTC
file header and exact 6x6 block payload size, then wrapped in a 52-byte PVR v3 header
(PixelFormat ASTC_6x6 = 31, sRGB colour space). Output names are
`<asset-base>.astc.pvr`, matching `TextureAssetVariantResolver`. The converter writes
per-file byte savings to `.astc-conversion.json`.

## Runtime selection

After Axmol creates its Vulkan device, Falkana probes ASTC support. If ASTC is supported
and a PVR variant exists, `AxmolTextureAssetLoader` loads it and the sprite-frame cache
binds the plist to that texture. Otherwise it loads the original PNG. No ETC2 or other
compressed asset variant is selected.

ASTC 6x6 stores 16 bytes per 36 texels (about 3.56 bits per pixel), reducing GPU texture
storage and memory bandwidth versus RGBA8. APK size is measured separately: the PNG
fallback is retained, so packaging both variants can increase APK bytes even when GPU
memory use falls. The conversion report records the actual asset-set savings.

## Validation boundary

Android CI validates ASTC header/PVR wrapper logic and compiles the engine. A physical
device image comparison and runtime atlas-load test are still required before claiming
visual equivalence or measured performance gains.
