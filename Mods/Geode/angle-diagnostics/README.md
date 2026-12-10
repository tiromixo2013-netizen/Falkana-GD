# Falkana ANGLE Diagnostics — Geode module

This is the Geode-side settings and logging component only.

## What it currently does
- Adds a persistent **Request ANGLE backend** setting, default **OFF**.
- Marks the preference as restart-required.
- Writes a structured ANGLE diagnostic snapshot to the Geode log.
- Clearly reports runtime bridge, EGL ownership, Cocos GLES dispatch, and Vulkan queue submission as **NOT VERIFIED** until native evidence is connected.

## What it deliberately does not do
A Geode mod is loaded after the Android/Cocos EGL host has normally created its context. This module does not attempt late `dlopen`, global symbol interposition, or pretend that changing a setting reroutes existing GLES calls.

## Android log location
`Android/media/com.geode.launcher/game/geode/logs`

Search for:
`FALKANA ANGLE DIAGNOSTIC`

## Remaining integration gate
Connect the saved startup preference to the early Android host/bootstrap that creates the EGL context, then feed real runtime facts back to this module through a versioned native diagnostic bridge. Only then may these fields be reported as PASS:
- ANGLE EGL context owner and renderer
- original Cocos GLES import ownership
- ANGLE Vulkan backend/device
- real Cocos frame queue submission/presentation

The original Geometry Dash Cocos library and game logic must remain unchanged.
