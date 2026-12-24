# C++ gameplay-core port status

## Added in this commit
- \`include/falkana/gameplay/physics.hpp\`: typed, engine-independent gameplay state, motion and collision interfaces.
- \`src/gameplay/physics.cpp\`: substep motion scaffold, injected jump/platformer callbacks, AABB collision detection/resolution, OBB SAT overlap and bounds.
- \`tests/gameplay/physics_tests.cpp\`: standalone smoke tests.
- No Cocos headers or runtime calls are required by this core.

## What is directly supported by the recovered binary
The original PlayerObject update path captures previous position, clears per-frame displacement, calls jump update before mode-specific movement, applies vertical acceleration through a velocity helper, computes horizontal displacement, and then updates state/presentation. The game layer uses bounded simulation substeps and collision processing after player integration. Collision code uses AABB/OBB geometry and separate contact/ground response.

## Deliberate gaps (not guessed)
Exact gravity, speed, jump impulse, per-mode multipliers, field layout, slope response, ring/spider/wave/ship special movement and collision tie-breaking still require extraction of constants and failed-function instruction analysis. Supply these via tuning/adapters only after evidence is mapped. This first C++ core is a clean integration scaffold, not yet a bit-exact Geometry Dash implementation.

## Build
Configure this directory as a standalone CMake project:
\`cmake -S . -B build && cmake --build build && ctest --test-dir build --output-on-failure\`
