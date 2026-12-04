# Geometry Dash 2.2081 APK audit

Source: private `Falkana-GD-Assets` release asset `Geometry_Dash_2.2081.apk`.

Verified source:
- Size: 179,868,202 bytes
- SHA-256: `51a49f68c7b241031ee66c00121d9c2f8feb74ac583f12d4b5006c47b31947b0`
- ZIP entries: 6,177
- Asset files: 6,148
- Resource files: 16

## APK runtime

The APK contains:
- `lib/arm64-v8a/libcocos2dcpp.so` (19,077,352 bytes)
- `lib/arm64-v8a/libfmod.so` (1,179,784 bytes)
- 32-bit ARM equivalents under `lib/armeabi-v7a/`
- A single `classes.dex`

The ARM64 `libcocos2dcpp.so` is an AArch64 ELF shared object. Its dynamic dependencies include `libfmod.so`, `libGLESv2.so`, Android logging, zlib, and the standard Android C/C++ libraries. This confirms that the shipped original runtime uses the GLES path; it is not a Vulkan game binary that can simply be relinked into Axmol.

## Packaged game data

The APK contains 6,148 asset files:
- 3,102 PNG images
- 2,561 plist files (sprite/animation metadata and related data)
- 300 OGG files
- 124 BMFont `.fnt` files
- 33 MP3 files
- 27 TXT files
- 1 DAT file

Important files include:
- `assets/objectDefinitions.plist`
- `assets/LevelStats.dat`
- `assets/levels/*.txt`
- Sprite sheets and matching plist atlases
- Particle and animation plist definitions
- Music and sound assets

The packaged built-in level files include IDs 1–22, 3001, and 5001–5004.

## Built-in level encoding

The `assets/levels/<id>.txt` files are not plain object streams. They are URL-safe Base64 payloads containing gzip-compressed data. After decoding and decompressing, the first section contains comma-separated metadata pairs, followed by a semicolon and the object stream. Each object then uses numeric property-key/value pairs and semicolons between objects.

Example of the observed decoded shape:

```text
kS29,1_40_2_62_3_255_4_0_5_0,kA14,,kA6,0;1,29,2,135,3,135,7,158,8,3,9,255,10,10;...
```

The existing `GdLevelObjectStream` parser handles only the already-decompressed object section. `GdLevelCodec` and `GdLevelDocumentParser` now add Base64/gzip decoding and retain the header metadata separately.

## Migration implications

1. Copy the original assets as source data into the private assets package; do not flatten or rename sprite-sheet/plist pairs.
2. Decode level files before passing object records to `GdLevelObjectStream`.
3. Preserve unknown metadata and object properties so newer 2.2 fields are not discarded.
4. Rebuild rendering, audio, gameplay, input, and platform services against Axmol/Vulkan. The original Cocos2d binary is a reference artifact, not the new Vulkan runtime.
5. Physics parity remains unverified until the migrated runtime is exercised against original level behavior and measured test cases.

This audit is based on the verified APK archive and extracted package inventory. It does not claim that the original game's C++ source code is present in the APK.
