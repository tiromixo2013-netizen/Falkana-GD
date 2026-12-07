# Vulkan 1.1 Feature Safety Gates

This document is the acceptance contract for Vulkan code in Falkana-GD. The
baseline target is Android ARM64 with Vulkan 1.1. A successful compile is not
evidence that a feature is supported by the physical device or safe to enable.

## 1. Version and capability discovery

- Query `vkEnumerateInstanceVersion` when available; otherwise treat the
  instance API ceiling conservatively.
- Query `VkPhysicalDeviceProperties::apiVersion` for the selected physical
  device. Require Vulkan 1.1 for the Vulkan 1.1 runtime path; do not infer the
  device version from the loader version.
- Enumerate instance and device extensions and enable only extensions actually
  returned by the corresponding enumeration call.
- Query core features with `vkGetPhysicalDeviceFeatures`. Query Vulkan 1.1
  feature structures through `vkGetPhysicalDeviceFeatures2` only when the
  Vulkan 1.1 path is available.
- Build the enabled-feature chain from the exact features the implementation
  will use. Every enabled bit must be supported. Do not pass a copied
  all-features structure to `vkCreateDevice`.
- Treat optional capabilities as optional. Missing optional capability selects
  a tested fallback; it must not prevent baseline startup.

## 2. Explicit Vulkan 1.1 baseline

The baseline must not require Vulkan 1.2/1.3 core features or extensions that
promote later functionality. In particular, do not make these prerequisites:
dynamic rendering, synchronization2, timeline semaphores, descriptor indexing,
buffer device address, or maintenance4.

Use Vulkan 1.1 render passes/framebuffers, ordinary binary semaphores and
fences, conventional descriptor sets, and explicit pipeline barriers unless
a separately capability-gated path is added and tested.

Do not assume optional Vulkan 1.1 features such as multiview, protected memory,
sampler YCbCr conversion, shader draw parameters, or 16-bit storage are
supported. Query each feature and its required extension/format support before
use.

## 3. Device and queue creation

- Select a physical device only after checking API version, required queue
  capabilities, surface support, and required formats.
- Query queue-family properties and presentation support for the actual
  Android surface. Graphics and present queues may differ; support that case
  explicitly or reject it with a clear diagnostic.
- Enable `VK_KHR_swapchain` only when enumerated and only for a surface-backed
  presentation device.
- Do not enable device extensions by name without checking availability.
- Keep the requested device feature list minimal and auditable.

## 4. Memory and resource correctness

- Select memory types by checking the resource's `memoryTypeBits` against
  `VkPhysicalDeviceMemoryProperties`; never assume a fixed memory-type index.
- Respect `bufferImageGranularity`, `nonCoherentAtomSize`, alignment and
  allocation requirements reported by Vulkan.
- Flush/invalidate non-coherent mapped memory using atom-aligned ranges.
- Do not recycle or destroy a resource until all GPU work referencing it has
  completed. Use fences/timeline only where supported; baseline synchronization
  uses fences and binary semaphores.
- Track image layouts per subresource and issue barriers with correct old/new
  layouts, access masks, and pipeline stages.

## 5. Synchronization and presentation

- Every producer/consumer dependency must have an explicit and valid
  synchronization edge.
- Validate stage/access-mask combinations against the Vulkan 1.1 rules.
- Acquire, submit, and present must handle
  `VK_ERROR_OUT_OF_DATE_KHR`, `VK_SUBOPTIMAL_KHR`, surface loss, and device
  loss without reusing invalid swapchain resources.
- Recreate swapchain-dependent framebuffers, views, and synchronization state
  as one controlled lifecycle operation.
- Do not claim presentation works merely because swapchain creation succeeds:
  submit a command buffer and call `vkQueuePresentKHR` in the device probe.

## 6. Shader and pipeline gates

- Compile shaders to SPIR-V compatible with the selected Vulkan 1.1 target.
- Validate SPIR-V before packaging; reject unsupported capabilities and
  extensions.
- Check descriptor set layouts, vertex input formats/strides/offsets, render
  pass compatibility, push-constant ranges, and pipeline-layout compatibility.
- Cache pipelines only with a key that includes every state item affecting
  pipeline compatibility.

## 7. Validation and release policy

Development builds should enable `VK_LAYER_KHRONOS_validation` when the layer
is installed and available, and should enable synchronization validation when
supported by that layer. Validation layers are diagnostics, not a production
runtime dependency.

A Vulkan feature is not accepted until all applicable gates pass:

1. Source/API audit confirms Vulkan 1.1 compatibility.
2. Capability discovery proves device support.
3. ARM64 build and SPIR-V validation pass.
4. Validation-layer run has no relevant errors.
5. Android device test covers resource creation, command submission, and
   presentation.
6. Geometry Dash integration test preserves startup, rendering, frame pacing,
   physics, collisions, audio timing, and teardown.

Record the device name, vendor/device IDs, driver version, API version,
enabled extensions/features, queue-family selection, and validation output for
each device test. Never report a feature as working based on compilation alone.

## 8. ANGLE boundary

ANGLE's Vulkan backend and Falkana's native Vulkan path are separate layers.
Building ANGLE with Vulkan enabled does not prove that Geometry Dash uses
Vulkan, nor does it prove that Falkana's own Vulkan feature set is supported.
Keep ANGLE runtime validation and Falkana renderer validation as separate
test results.
