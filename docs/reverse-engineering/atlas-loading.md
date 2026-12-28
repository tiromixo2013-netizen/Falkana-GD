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


## Resource resolution findings (expanded export, runs 52177368524 and 52181460995)

The second Ghidra export recovered the core CCFileUtils resolution functions:

- fullPathForFilename at 0x00c06f2c.
- getPathForFilename at 0x00c05278.
- setSearchPaths at 0x00c062e8.
- addSearchPath at 0x00c067cc.
- setSearchResolutionsOrder at 0x00c09110.
- addSearchResolutionsOrder at 0x00c0950c.
- Android isFileExist at 0x00c0b2c4.

Observed behavior:

1. fullPathForFilename first checks absolute/existing paths and consults a cached full-path map before searching.
2. Search consults both the search-path vector and resolution-order vector. `fullPathForFilename` selects branch 0 below content scale 2.0, branch 1 from 2.0 to below 4.0, and branch 2 at 4.0 or above. The constants were byte-dumped directly from the ARM64 image in export run `52307581122`: branch 0 uses the exact suffix `-uhd` (constant `0x01019c98`), branch 1 uses `-hd` (constant `0x01019ca0`), and branch 2 uses no suffix. `addSuffix` inserts the suffix before the filename extension. `shouldUseHD()` is a separate helper and returns true only when content scale is exactly 2.0; do not conflate this boolean helper with the three-way filename resolution branches.
3. setSearchPaths clears and rebuilds the search-path vector, normalizes directory separators by ensuring a trailing slash, and inserts the default resource root at the front if it is not already present.
4. addSearchPath normalizes a path similarly and appends it after the default root unless already present.
5. setSearchResolutionsOrder clears its resolution-to-search-path map, normalizes entries with a trailing slash, and stores the supplied order. It also ensures an empty-string resolution entry exists as a fallback. addSearchResolutionsOrder appends an entry.
6. `CCFileUtils::init` adds the default resource-root string (the Android initializer sets it to `assets/`) to the search-path vector, and adds an empty-string resolution fallback. `CCFileUtilsAndroid::init` sets the default resource root to `assets/` before calling the base initializer. `AppDelegate::applicationDidFinishLaunching` obtains `sharedFileUtils()` and writes `/data/data/com.robtopx.geometryjump/` into the `CCFileUtils` object at offset `+0x78`; the constructor initializes that string slot empty. This is a `CCFileUtils` field write, not an AppDelegate-owned field. The export does not prove its semantic member name, so keep it unnamed until the getter/setter relationship is recovered. The startup function does not call the search-path or resolution-order setters. Incoming references to setter entry points are data/vtable references rather than identified direct startup calls; no concrete runtime list arguments were recovered.
7. Android isFileExist checks absolute paths with the filesystem. Relative paths are prefixed with the Android resource root and tested against the APK ZIP archive opened at getApkPath() + assets/.

Important limit: the three-way suffix selection and Android `assets/` root initialization are now proven, but any runtime-populated search-path/resolution-order values remain unresolved. The AppDelegate field at `+0x78` is recorded without assigning it a semantic name. Do not hard-code a resource priority until the runtime vectors are recovered.

## Next extraction target

Trace indirect/vtable invocations or other initialization mechanisms that might populate the search-path and resolution-order vectors. The direct AppDelegate startup export did not reveal setter calls. Then implement the Axmol resolver using the now-proven `-uhd` / `-hd` / no-suffix branches plus recovered ordered search vectors, and validate it against the APK ZIP contents.

## Full-library analysis checkpoint (run 52307581186)

The complete ARM64 APK analysis succeeded and produced a 172.5 MB artifact. Its `libcocos2dcpp.so` inventory contains 26,604 function records: 26,450 decompiled successfully and 154 remain failed. `libfmod.so` contains 6,249 function records and all 6,249 decompiled successfully. These are Ghidra decompiler outcomes, not a count of game-owned functions; the Cocos library is mixed engine/game code and still requires the separate ownership-boundary pass. The failed set includes movement/player-mode and object-lifecycle routines (for example `updateMove`, `updateJump`, `toggleRobotMode`, `applyEnterEffect`, and `updateVisibility`), so these failures must not be treated as recovered behavior.

## What is not yet proven

- Any runtime caller and actual argument values used to populate search paths and resolution order.
- Any runtime caller and actual argument values used to populate search paths and resolution order, and the exact resolved physical path for each logical resource name.
- Whether every listed resource exists in the selected APK/resource package variant.
- A runtime-equivalent Axmol implementation or visual validation on the M14/A05.

## Axmol porting constraints

1. Keep the phase machine and its ordering/timing separate from the Axmol frame-cache adapter; preserve delayed phase progression until the original scheduling semantics are recovered and tested.
2. Implement a resource resolver only after startup search-path and resolution-order values are recovered.
3. Respect the below-2x `-uhd`, 2x-to-below-4x `-hd`, and 4x-and-above unsuffixed branches, plus ordered resolution fallback; do not guess search-path priority.
4. Register frames from plist metadata, including metadata.textureFileName and fallback-to-.png behavior.
5. Keep Robot_AnimDesc.plist on a separate animation-descriptor pipeline.
6. Build gameplay batch-node equivalents using the six explicit texture inputs, without retaining Cocos types or ABI wrappers.
7. Test phase order, duplicate plist registration, missing texture, metadata texture override, fallback filename derivation, resolution-order fallback, and gameplay texture-to-batch associations.
