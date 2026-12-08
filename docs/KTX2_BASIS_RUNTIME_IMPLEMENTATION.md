# KTX2 + Basis Universal runtime integration

Status: implementation branch. The pinned Basis Universal KTX2 transcoder adapter is
compiled into the Android Falkana target when `FALKANA_ENABLE_KTX2_BASIS=ON`.
It is not enabled for original Geometry Dash/Cocos assets.

## Dependency
- Basis Universal pinned to commit `c9891ef68870d5e9e46b4ba73a9d7be960e2a019`.
- Build examples, Python bindings, encoder extras, SSE, OpenCL and ASTC encoder off.
- KTX2/Zstd support remains enabled.
- Compile the transcoder with `-fno-strict-aliasing`.

## Runtime contract
- Supports KTX2 2D and cubemap assets, mipmaps and array layers; rejects 3D and video.
- ASTC 6x6 LDR, ETC2 RGBA8 and RGBA32 output targets.
- Carries sRGB/linear metadata from the KTX2 DFD to the upload caller.
- Maximum source size 64 MiB, maximum decoded output per asset 64 MiB,
  maximum dimension 8192, maximum 256 array layers.
- Basis lookup tables initialize once; each worker owns a local transcoder.
- Complete all faces/layers for a mip before moving to the next mip (UASTC+Zstd).
- Run on a bounded worker queue, never on the render thread.
- Return per-mip/layer/face payloads from the worker transcoder.
- On the render thread, the Axmol adapter uploads 2D single-layer mip chains with `Texture2D::initWithSpec` and `TextureDesc::colorSpace`.
- Cubemaps and arrays currently fall back; add their upload path only after backend validation.
- Caller must fall back to existing PVR/PNG loading on failure.

## Format policy
Query exact Vulkan format support for sampled-image and transfer-destination use,
including sRGB variants. Prefer ASTC 6x6, then ETC2 RGBA8, then RGBA32.
Do not infer support from the GPU brand or Android version.

## Compatibility boundary
Use KTX2 only for Falkana-owned sandbox/test assets initially. Keep the original
Geometry Dash asset pack on its existing Cocos/PVR/PNG path until pixel parity,
alpha, orientation, mipmap, color-space and memory tests pass on Galaxy A05
(Mali-G52 MC2) and Galaxy M14 4G (Adreno 610). The transcoder output is not yet
uploaded through the live Vulkan resource store in this commit.
