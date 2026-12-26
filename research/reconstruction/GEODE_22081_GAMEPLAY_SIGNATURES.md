# Geode 2.2081 gameplay signature cross-check

Pinned Geode bindings source:
- Repository: https://github.com/geode-sdk/bindings
- Commit: `3cb8b7f7e1a699f6862bf1b2a4f7c0dfd66188aa`
- File: `bindings/2.2081/GeometryDash.bro`
- Blob inspected: `1d194f26246c69adf609a136d0d8056a4702a739`

## GJBaseGameLayer

Broma declares:
- `virtual void update(float dt)` — around line 7380.
- `virtual void updateTimeWarp(float timeWarp)` — around line 7415.
- `void processMoveActionsStep(float dt, bool visibleFrame)` — around line 7642.

## PlayerObject

Broma declares:
- `virtual void update(float dt)`
- `void updateMove(float dt)`
- `void updatePlayerForce(cocos2d::CCPoint velocity, bool additive)`
- `void updateStaticForce(float rotation, float staticForce, bool additive)`
- `void updateStateVariables()`
- `void resetStateVariables()`
- `void updateJumpVariables()`
- `void collidedWithObjectInternal(float dt, GameObject* object, cocos2d::CCRect rect, bool skipCheck)`
- `void collidedWithSlopeInternal(float dt, GameObject* object, bool forced)`

These are declarations and platform-specific address metadata, not function bodies. The checked-in Broma lines include Windows, macOS, Apple Silicon and iOS addresses, not Android ARM64 function addresses. Android addresses must come from the exact 2.2081 APK's ELF/Ghidra output and be validated against load bias and symbol mapping.

## GameObject geometry

Broma declares (around lines 6180–6389):
- `virtual cocos2d::CCRect const& getObjectRect()`
- `virtual cocos2d::CCRect getObjectRect(float width, float height)`
- `virtual cocos2d::CCRect const& getObjectRect2(float width, float height)`
- `cocos2d::CCRect* getObjectRectPointer()`
- `bool slopeFloorTop()` and `bool slopeWallLeft()`
- `double slopeYPos(GameObject*)`, `double slopeYPos(cocos2d::CCRect)`, and `double slopeYPos(float x)`

## Why this matters to Falkana

Use Broma to lock down names, parameter types, return types, inheritance and virtual declarations. Use Android64 Ghidra output for Android addresses and disassembly. Use the separately MIT-licensed verified 2.2081 source reconstruction only for methods whose implementation it actually contains. Keep all three evidence classes separate; a Broma signature is not proof of the method body or Android ABI.
