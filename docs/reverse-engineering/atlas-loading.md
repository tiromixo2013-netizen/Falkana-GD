# Geometry Dash 2.2081 atlas loading recovery

Source: ARM64 decompilation of `libcocos2dcpp.so`, exported by the successful
GitHub Actions run `52175520985` (artifact `playlayer-object-creation-export`).
This document records observed behavior only; it is not an Axmol implementation.

## Correct function boundaries

- `LoadingLayer::loadAssets` starts at `0x006c4530`.
- The earlier anchor `0x006c4564` is an instruction inside that function, not a function entry.
  The export therefore reports that anchor as `NOT_FOUND`, while its caller/xref data
  correctly identifies `loadAssets`.
- `GJBaseGameLayer::setupLayers` starts at `0x0099ea34`.

## LoadingLayer::loadAssets phase machine

The phase counter is the 32-bit field at `this + 0x198`. Each invocation performs
one phase, increments the counter, updates progress to `(phase + 1) * 7`, then
schedules another invocation after a delay. Phase 14 completes loading and exits
through `loadingFinished`. The observed sequence is:

| Phase | Resource operations |
|---:|---|
| 0 | `GJ_GameSheet.png` then register `GJ_GameSheet.plist` |
| 1 | `GJ_GameSheet02.png` then register `GJ_GameSheet02.plist` |
| 2 | `GJ_GameSheet03.png` + `GJ_GameSheet03.plist`; then `GJ_GameSheetEditor.png` + `GJ_GameSheetEditor.plist` |
| 3 | `GJ_GameSheet04.png` + `GJ_GameSheet04.plist`; then call texture-cache async-preparation |
| 4 | `GJ_GameSheetGlow.png` + `GJ_GameSheetGlow.plist` |
| 5 | `FireSheet_01.png/.plist`; `GJ_ShopSheet.png/.plist`; standalone `smallDot.png`, `square02_001.png`; `GJ_ParticleSheet.png/.plist`; `PixelSheet_01.png/.plist` |
| 6 | `CCControlColourPickerSpriteSheet.png/.plist`; standalone `GJ_gradientBG.png`, `edit_barBG_001.png`, `GJ_button_01.png`, `slidergroove2.png`, `sliderBar2.png` |
| 7 | Standalone `GJ_square01.png` through `GJ_square05.png`, and `gravityLine_001.png` |
| 8 | Initialize BMFont resources `chatFont.fnt`, `goldFont.fnt`, `bigFont.fnt`; preload `goldFont.png` and `bigFont.png` |
| 9 | `ObjectManager::setup`; load `Robot_AnimDesc.plist` through the separate `CCAnimateFrameCache`; invoke `CCContentManager::addDict(true)` three times; initialize achievement and object toolboxes |
| 10 | No resource operation in this branch; phase still advances |
| 11 | Update a GameManager state flag, conditional on the observed state bytes |
| 12 | Create the text-input node using `Temp`, `Thonburi`, and `bigFont.fnt` |
| 13 | Create/attach the circle-wave effect unless the loading layer's flag suppresses it |
| 14 | Configure director/FPS, mark app loading finished, update menu music/achievements when applicable, then call `loadingFinished` |

For atlas registration in phases 0–7, the observed order is texture `addImage(..., false)`
followed by `CCSpriteFrameCache::addSpriteFramesWithFile(plist)`. Do not reorder these
operations without a behavioral test.

## SpriteFrameCache registration semantics

Recovered overloads:

- `0x00c1baf4 addSpriteFramesWithFile(const char*)`: checks its internal registered-file
  set; loads the plist dictionary through `CCContentManager::addDict`; checks plist
  `metadata.textureFileName`; if absent/empty, derives a texture filename from the plist
  name by replacing its extension with `.png`; loads the texture and, if successful,
  registers the dictionary's frames; finally records the plist key as loaded.
- `0x00c1a758 addSpriteFramesWithFile(const char*, const char*)`: loads the explicit
  texture through `CCTextureCache::addImage`, then delegates to the texture overload.
- `0x00c1a718 addSpriteFramesWithFile(const char*, CCTexture2D*)`: loads the plist
  dictionary through `CCContentManager::addDict` and delegates to
  `addSpriteFramesWithDictionary`.
- `0x00c197b8 addSpriteFramesWithDictionary`: performs the actual frame dictionary
  registration.

The main `loadAssets` call uses the one-argument plist overload. Although it explicitly
preloads the matching PNG first, the plist overload itself can obtain a texture using
its metadata or filename fallback. The texture cache should naturally avoid duplicate
decoding when the same resolved path is requested again.

## Gameplay layer setup is a separate path

`GJBaseGameLayer::setupLayers` at `0x0099ea34` explicitly requests these textures:

- `GJ_GameSheet.png`
- `GJ_GameSheet02.png`
- `GJ_ParticleSheet.png`
- `GJ_GameSheetGlow.png`
- `FireSheet_01.png`
- `PixelSheet_01.png`

It then creates multiple `CCSpriteBatchNode::createWithTexture` instances from those
texture objects and attaches them to gameplay layers. This function does not itself
register those six plist files; it consumes texture objects for batch nodes. The earlier
loading phase is responsible for frame-cache registration.

## What is not yet proven

- HD/SD or device-specific resource selection order. `CCTextureCache::addImage`
  delegates filename resolution to `CCFileUtils`; the export did not yet recover the
  concrete search-path and resolution-order setup. Do not hard-code `-hd`/SD suffix rules.
- The exact resolved on-disk path for each logical resource name.
- Whether every listed resource exists in the selected APK/resource package variant.
- A runtime-equivalent Axmol implementation or visual validation on the M14/A05.

## Axmol porting constraints

1. Keep the phase machine and its ordering/timing separate from the Axmol frame-cache
   adapter; preserve the delayed phase progression until the original scheduling semantics
   are recovered and tested.
2. Implement a resource resolver that matches the original `CCFileUtils` behavior only
   after its search-path/resolution-order setup is recovered.
3. Register frames from the plist metadata, including `metadata.textureFileName` and the
   fallback-to-`.png` rule; do not infer atlas texture names solely from the frame map.
4. Keep `Robot_AnimDesc.plist` on a separate animation-descriptor pipeline; it is not an
   ordinary SpriteFrameCache atlas.
5. Build gameplay batch-node equivalents using the six explicit texture inputs, but do not
   recreate Cocos batch-node semantics by retaining Cocos types or ABI wrappers.
6. Add tests for phase order, duplicate plist registration, missing texture, metadata texture
   override, fallback filename derivation, and gameplay texture-to-batch associations.
