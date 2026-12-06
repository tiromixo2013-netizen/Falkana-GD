# Geometry Dash 2.2081 buffer ABI slice

This slice adds original-facing buffer API semantics for glGenBuffers, glDeleteBuffers, glBindBuffer, glBufferData, glBufferSubData, and glGetError, plus a Vulkan command bridge adapter.

## Correctness decisions

- GL object names are generated independently from Axmol resource allocation. The RHI buffer is created only when the first non-zero glBufferData arrives.
- A zero-sized glBufferData is valid and leaves a buffer object with no RHI storage. A later non-zero allocation creates the RHI resource.
- The API owns a CPU shadow of each buffer. Every partial glBufferSubData submits a full shadow snapshot as a storage replacement. This avoids the known Axmol DYNAMIC per-frame backing mismatch where a partial write can leave other in-flight copies stale.
- Full-snapshot replacement favors GL persistence correctness over allocation cost. Do not optimize to in-place partial writes until a device test proves persistence across MAX_FRAMES_IN_FLIGHT + 1 frames.
- glGetError implements the first-error latch for validation cases in this slice. C ABI exports are present in Falkana, but the original game loader/context must still install the active adapter before those symbols can serve the original binary.

## Not claimed

This does not yet load libcocos2dcpp.so, redirect all 84 GLES imports, or provide the full GL state machine. libGLESv2.so remains in the original binary dependency list. The API is not device-verified until Vulkan device creation succeeds on the target phone.

## Explicit limitation

The current adapter assigns one GL buffer object to the first target used for it and rejects binding that same name to the other target. GLES buffer objects can be rebound across targets; full cross-target aliasing requires the Vulkan resource store to represent both vertex and index views (or a verified Axmol path that safely accepts one RHI buffer for both). This is intentionally not claimed as complete until Geometry Dash call sites are audited and the dual-binding path is implemented/tested.
