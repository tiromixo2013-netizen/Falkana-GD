# Vulkan Memory Budget and RAM Reduction Strategy

Status: diagnostic additions committed; no allocator replacement or measured device-memory reduction claimed.

Target: Falkana-GD Android ARM64, Vulkan 1.1 baseline, Snapdragon 680 / Adreno 610. All decisions must be validated on the actual Samsung firmware.

## Verified design rules

- Vulkan memory heaps and memory types are queried from the physical device. A heap is not the same thing as Android's total system RAM.
- `VK_EXT_memory_budget` is optional. When advertised, heapBudget/heapUsage are driver-reported accounting values, not a guarantee of free physical RAM for the whole OS.
- `HOST_VISIBLE`, `HOST_COHERENT`, `HOST_CACHED`, and `DEVICE_LOCAL` are separate properties. Do not infer UMA behavior or skip staging solely from the SoC marketing description.
- External-memory extensions enable specific sharing contracts; they do not make arbitrary Vulkan resources zero-copy.
- Memory aliasing is valid only for compatible requirements and non-overlapping live ranges, with correct synchronization and aliasing barriers.
- Lazily allocated memory is optional and intended for eligible transient attachments. It does not expose GMEM as an application-managed heap.
- 16-bit formats can reduce storage for selected data, but require format-feature checks, range/precision validation, and visual tests. Subgroup operations are primarily an execution/shader feature, not a general RAM reduction mechanism.

## Implemented diagnostics

`AxmolVulkanCapabilityProbe` logs:
- Physical-device identity, Vulkan API and driver versions.
- Device extensions and selected feature queries.
- Queue-family capabilities.
- Every memory type's heap index and property flags.
- Every heap's size and device-local/multi-instance flags.
- Per-heap budget and usage only when `VK_EXT_memory_budget` is advertised.
- Format feature support for selected 8/16/32-bit color and depth formats.

The probe is read-only. It does not enable extensions, change Axmol's VkDevice, or alter memory allocations.

## Current temporal allocation cost

The current temporal classes, if explicitly initialized at full target dimensions, allocate:
- Two RGBA8 color-history images.
- One RGBA8 motion output.
- One RGBA8 linear-depth output.

The nominal image payload is 16 bytes per pixel across all four images, excluding alignment, render-target overhead, and driver allocations. These classes are not connected to the current static level scene and are not allocated by that scene today. Do not count them as current app memory use.

Before temporal integration:
1. Make temporal capture opt-in and allocate only when an enabled consumer needs it.
2. Use the smallest validated resolution for each output; do not blindly allocate all outputs at display resolution.
3. Consider packing motion into a validated 16-bit pair and depth into a suitable compact representation only after shader precision/error tests.
4. Reuse transient allocations only when lifetimes do not overlap and resource requirements are compatible.
5. Release staging/preparation CPU vectors immediately after their final use; this was added to level construction to reduce peak CPU-side RAM.
6. Measure Android process PSS/RSS and Vulkan heap budget/usage on device before claiming savings.

## Not yet implemented

- No custom Vulkan allocator or suballocator.
- No external-memory sharing path.
- No memory aliasing path.
- No lazy transient attachment path.
- No guaranteed GMEM/tile-local path.
- No measured RAM/bandwidth reduction on the M14.
