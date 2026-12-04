# Falkana Mods — Runtime Contract (initial)
The mod platform is part of Falkana itself, not an overlay or a separate Geode installation. Mods target the Falkana host API and the exact Falkana game build.

## Implemented in this milestone
- Versioned host API.
- Mod metadata and requested capabilities.
- Host-side registration, API compatibility checks, capability grants, and load/enable/disable/unload lifecycle.
- Lifecycle tests in the Core CTest suite.

## Security boundary
This registry accepts trusted host-compiled modules only. It does not load arbitrary native libraries from downloaded packages. A future package system must add manifest parsing, signature/hash verification, dependency and version resolution, explicit user consent, and a sandboxed script runtime before third-party code is executed. Native modules should be developer-signed and require an app restart.

## Integrated manager
The in-game manager will provide installed/available lists, per-mod details, compatibility status, requested permissions, enable/disable, settings, and failure logs. Package discovery/download and archive validation must run away from the render thread. The UI will call this registry rather than implementing a second lifecycle.

## Compatibility
Every package must declare its target Falkana API version and supported game build range. A package built for Geode or vanilla Geometry Dash is not assumed to be binary-compatible with Falkana. An adapter is possible only where the original API semantics are intentionally implemented and tested.
