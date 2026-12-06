# Falkana graphics bridge handshake test

This first engine-owned handoff contract verifies that binary-facing command
intake can enqueue typed engine commands, deliver them to a Vulkan backend
interface in FIFO order, and preserve upload payload bytes.

The automated test uses a recording Vulkan sink. It validates command
transport and ordering only; it does not claim GPU rendering, complete GLES
semantic coverage, or original Geometry Dash runtime compatibility. The
production Vulkan sink must map commands to native Vulkan resources and
command-buffer work using Falkana's existing Axmol Vulkan binding and render
callback.

During migration, keep the original libGLESv2.so dependency loader-resolvable
if required by the original ELF. A retained compatibility file must be only
an ABI-preserving trampoline into Falkana's command intake: no GLES renderer
and no calls to Android's GLES driver. Do not remove required symbols until
all 84 imports are covered and original-binary loading is validated.
