# 20-way parallel Core build gates

This workflow splits the current Core executable targets into 20 independent
GitHub Actions jobs. Each shard has its own CMake build directory, builds only
its assigned targets, and runs the matching CTest entries. The matrix disables
fail-fast so one broken shard does not cancel the other 19.

This is a parallel validation layer, not a claim that the remaining Vulkan
renderer implementation is complete. Passing Core shards prove only the
compiled targets and tests listed in this workflow. They do not prove ANGLE
translation on device, original GLES import redirection, Vulkan pipeline
creation, or launch of the original Geometry Dash binary.

Targets discovered from Core/CMakeLists.txt: 66
CTest registrations discovered: 66
