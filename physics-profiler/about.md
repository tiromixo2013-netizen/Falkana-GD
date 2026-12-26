# Physics CPU Profiler

A measurement-only Geode mod for Geometry Dash 2.2081 Android ARM64.

It records call counts, inclusive CPU time, exclusive CPU time, and maximum observed time for the game-layer update, substep/action processing, area effects, collision checks, and player update functions. It does not alter TPS, delta time, physics state, collision behavior, or rendering.

Results are emitted to the Geode log every three seconds while a PlayLayer is active. Inclusive timings contain child calls; use exclusive timings when comparing nested stages to avoid double counting.
