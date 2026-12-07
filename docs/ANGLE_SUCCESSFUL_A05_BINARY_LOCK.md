# Locked ANGLE runtime selected for retail Geometry Dash integration

Status: exact ARM64 ANGLE runtime artifact retained as the baseline for the retail-host integration spike. This lock does **not** claim that Geometry Dash itself is already running on ANGLE.

## Successful device identity

- ANGLE version string: `2.1.29774 git hash: bc40c398c334`
- Backend requested by the probe: Vulkan
- Verified device: Samsung Galaxy A05, Mali-G52 MC2
- Reported Vulkan: 1.3.278
- Reported GLES: OpenGL ES 3.2
- Successful probe diagnostic: `ANGLE_VULKAN_CONTEXT_READY=1`
- Successful ANGLE build workflow run: [47935843957](https://github.com/tiromixo2013-netizen/Falkana-GD/actions/runs/47935843957)
- ARM64 ANGLE artifact ID: `16114655282`

## Immutable library SHA-256

These hashes are from the successful run's `angle-android-arm64-vulkan-libs` artifact. The four files must be treated as one matched runtime set.

| File | SHA-256 |
|---|---|
| `libEGL_angle.so` | `2fddec62287453924fbad4d004659f9277660be7ed14a12f69d552b491dba79a` |
| `libGLESv2_angle.so` | `75579571225f0e431c47a4695017a51f4deca38454a1887166cda38df0ff34fc` |
| `libGLESv1_CM_angle.so` | `9bcfa06d89d36b52cd8f54cf976e9d1225b20ec8512b2be7ccf03dab463105ab` |
| `libfeature_support_angle.so` | `b8ef9d4f8484f0757c7f2ee37747a8f61d7934ce2b5ed2e312c585e33348d22a` |

## Integration rule

Do not silently rebuild or substitute ANGLE with a different revision. Any new ANGLE artifact must pass the SHA-256 lock above before it can be used for the retail host. Do not rename the ANGLE SONAMEs to impersonate Android system libraries, and do not mix ANGLE EGL objects with system EGL objects.

## Remaining validation boundary

The successful probe used a native `SurfaceView` plus an explicitly loaded ANGLE EGL/GLES runtime. It proved a Vulkan-backed ANGLE context and surface presentation on the A05. It did **not** prove that the retail Geometry Dash `GLSurfaceView` or the original `libcocos2dcpp.so` GLES imports are dispatched through ANGLE. The next host-integration test must use this exact four-library set and preserve the retail renderer/lifecycle before a retail APK can be called integrated.
