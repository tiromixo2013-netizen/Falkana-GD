# Stage the user's original Geometry Dash assets

Falkana keeps the original Geometry Dash 2.2081 assets outside the public repository. The verified source APK is expected to have SHA-256:

`51a49f68c7b241031ee66c00121d9c2f8feb74ac583f12d4b5006c47b31947b0`.

The inspected APK inventory contains 6,148 files under `assets/` (168,096,817 uncompressed bytes), including:

- `assets/levels/1.txt` through the bundled main levels and bonus levels (27 level files).
- `GJ_GameSheet.plist/.png`, `GJ_GameSheet02.plist/.png`, and the remaining original atlases.
- Original SFX, music, icons, animation descriptors and other resources.

These files are proprietary game content, so they must not be committed to this public GitHub repository or placed in public CI artifacts. The staging tool extracts them locally from the user's own APK into `Content/`, where Axmol's Android asset-copy task can package them.

## Local preparation

From the Falkana-GD repository root, place the original APK on the computer and run:

```bash
python3 tools/prepare_original_gd_assets.py --apk /path/to/Geometry_Dash_2.2081.apk
```

On Windows, use the equivalent path, for example:

```powershell
py tools/prepare_original_gd_assets.py --apk "D:\\Games\\Geometry_Dash_2.2081.apk"
```

The script verifies the APK hash and ZIP integrity, checks for Level 1 and the two atlases already referenced by the Axmol scene, extracts only APK `assets/` entries, blocks path traversal, and refuses to overwrite conflicting files. It writes a local `.falkana-original-assets.json` manifest.

Then build the Vulkan ARM64 app using the configured Axmol Android environment:

```bash
gradle -p proj.android -P__1K_CMAKE_VERSION=3.31.0 :app:assembleVulkanParallelDebug
```

The resulting APK should include `assets/levels/1.txt` and the original atlas files. Verify the packaged APK before treating it as the next game-content milestone.

## Important boundary

Staging the original assets does not yet restore the original game's native gameplay runtime. The original `libcocos2dcpp.so` is a monolithic Cocos2d + game binary with direct GLES imports. Falkana still needs the verified gameplay/ABI bridge and the Axmol Vulkan renderer integration. Do not label the engine test build as a complete playable Geometry Dash replacement.
