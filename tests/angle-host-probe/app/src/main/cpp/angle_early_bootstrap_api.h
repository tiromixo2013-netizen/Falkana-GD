#pragma once
#include <cstdint>
#if defined(__cplusplus)
extern "C" {
#endif
#define FALKANA_ANGLE_BRIDGE_ABI_V1 1u
enum FalkanaAngleDiagnosticFlagsV1 : std::uint32_t {
 FALKANA_ANGLE_BOOTSTRAP_LOADED=1u<<0, FALKANA_ANGLE_EGL_CONTEXT_ANGLE=1u<<1,
 FALKANA_ANGLE_GLES_DISPATCH_ANGLE=1u<<2, FALKANA_ANGLE_COCOS_LIBRARY_VERIFIED=1u<<3,
 FALKANA_ANGLE_VULKAN_BACKEND=1u<<4, FALKANA_ANGLE_VULKAN_QUEUE_SUBMITTED=1u<<5,
 FALKANA_ANGLE_FRAME_PRESENTED=1u<<6, FALKANA_ANGLE_FALLBACK_SYSTEM_GLES=1u<<7,
 FALKANA_ANGLE_INIT_FAILED=1u<<8
};
struct FalkanaAngleDiagnosticsV1 {
 std::uint32_t abi_version, struct_size, flags, startup_requested;
 char egl_vendor[96], egl_version[96], gl_vendor[96], gl_renderer[160], gl_version[96], vulkan_device[160], last_error[256];
};
__attribute__((visibility("default"))) const FalkanaAngleDiagnosticsV1* falkana_angle_get_diagnostics_v1();
__attribute__((visibility("default"))) int falkana_angle_set_startup_request_v1(std::uint32_t enabled);
__attribute__((visibility("default"))) int falkana_angle_is_startup_requested_v1();
__attribute__((visibility("default"))) void falkana_angle_mark_v1(std::uint32_t flags);
__attribute__((visibility("default"))) void falkana_angle_set_runtime_info_v1(const char*,const char*,const char*,const char*,const char*,const char*,const char*);
#if defined(__cplusplus)
}
#endif
