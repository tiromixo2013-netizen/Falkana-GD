#pragma once
#include <cstdint>
#include <cstddef>

#define FALKANA_VK_BRIDGE_ABI_V1 1u
#define FALKANA_VK_SOLID_WHITE_TEXTURE_GENERATION_V1 UINT64_MAX

enum FalkanaVkBridgeFlag : std::uint32_t {
    FALKANA_VK_BOOTSTRAP_LOADED = 1u << 0,
    FALKANA_VK_BACKEND_LOADED  = 1u << 1,
    FALKANA_VK_INSTANCE_READY  = 1u << 2,
    FALKANA_VK_DEVICE_READY    = 1u << 3,
    FALKANA_VK_SWAPCHAIN_READY = 1u << 4,
    FALKANA_VK_FRAME_PRESENTED = 1u << 5,
    FALKANA_VK_INIT_FAILED     = 1u << 31
};

struct FalkanaVkDiagnosticsV1 {
    std::uint32_t abi_version;
    std::uint32_t struct_size;
    std::uint32_t flags;
    std::uint32_t reserved;
    char backend_path[256];
    char physical_device[128];
    char api_version[64];
    char last_error[256];
};

struct FalkanaVkVertexV1 {
    float x, y, u, v;
    std::uint8_t r, g, b, a;
};
struct FalkanaVkSpriteV1 {
    std::uint64_t texture_generation;
    std::uint32_t blend_src;
    std::uint32_t blend_dst;
    FalkanaVkVertexV1 vertices[4];
    // 0=normal, 1=stencil mask write, 2=stencil-tested content.
    std::uint32_t stencil_mode;
    std::uint32_t stencil_reference;
    std::uint32_t stencil_compare_mask;
    std::uint32_t stencil_write_mask;
    std::uint32_t stencil_compare_op;
    std::uint32_t stencil_fail_op;
    std::uint32_t stencil_depth_fail_op;
    std::uint32_t stencil_pass_op;
    // Per-draw Cocos GL scissor state. GL scissor coordinates use a bottom-left
    // origin; the Vulkan backend converts them to its framebuffer coordinate space.
    std::uint32_t scissor_enabled;
    std::int32_t scissor_x;
    std::int32_t scissor_y;
    std::int32_t scissor_width;
    std::int32_t scissor_height;
    // 0=quad sprite (6 indices), 1=single indexed grid triangle (3 indices).
    std::uint32_t draw_kind;
    // 0 selects the stock sprite shader; nonzero selects a registered custom Vulkan shader program.
    std::uint64_t shader_program_id;
};

struct FalkanaVkMeshV1 {
    std::uint64_t texture_generation;
    std::uint32_t blend_src;
    std::uint32_t blend_dst;
    std::uint32_t first_index;
    std::uint32_t index_count;
    std::uint32_t stencil_mode;
    std::uint32_t stencil_reference;
    std::uint32_t stencil_compare_mask;
    std::uint32_t stencil_write_mask;
    std::uint32_t stencil_compare_op;
    std::uint32_t stencil_fail_op;
    std::uint32_t stencil_depth_fail_op;
    std::uint32_t stencil_pass_op;
    std::uint32_t scissor_enabled;
    std::int32_t scissor_x;
    std::int32_t scissor_y;
    std::int32_t scissor_width;
    std::int32_t scissor_height;
};

static_assert(sizeof(FalkanaVkVertexV1) == 20, "FalkanaVkVertexV1 ABI size changed");
static_assert(sizeof(FalkanaVkSpriteV1) == 160, "FalkanaVkSpriteV1 ABI size changed");

extern "C" {
__attribute__((visibility("default")))
// May be called by Geode after dlopen from .geode resources; JNI_OnLoad is not required.
int falkana_vk_bootstrap_init_v1();

const FalkanaVkDiagnosticsV1* falkana_vk_get_diagnostics_v1();

__attribute__((visibility("default")))
int falkana_vk_startup_requested_v1();

// Persists the next-launch request. It never switches renderers in a live process.
int falkana_vk_set_startup_request_v1(std::uint32_t enabled);

__attribute__((visibility("default")))
// Initializes Vulkan instance/device/graphics queue/command pool without an Android surface or swapchain.
int falkana_vk_prepare_device_v1();

int falkana_vk_start_v1(void* native_window, std::uint32_t width, std::uint32_t height);

__attribute__((visibility("default")))
void falkana_vk_surface_changed_v1(void* native_window, std::uint32_t width, std::uint32_t height);

__attribute__((visibility("default")))
void falkana_vk_pause_v1();

__attribute__((visibility("default")))
void falkana_vk_resume_v1();

__attribute__((visibility("default")))
void falkana_vk_stop_v1();


enum FalkanaVkShaderStageV1 : std::uint32_t {
    FALKANA_VK_SHADER_VERTEX_V1 = 0,
    FALKANA_VK_SHADER_FRAGMENT_V1 = 1
};

// Compiles GLSL source to Vulkan 1.1 / SPIR-V 1.3 at runtime.
// The caller first queries required_size with output=nullptr/capacity=0,
// then calls again with a sufficiently large output buffer.
__attribute__((visibility("default")))
int falkana_vk_compile_glsl_to_spirv_v1(std::uint32_t stage, const char* source,
    std::size_t source_size, void* output, std::size_t output_capacity,
    std::size_t* required_size, char* error_message, std::size_t error_capacity);

// Creates Vulkan shader modules from validated Vulkan 1.1 SPIR-V bytecode.
__attribute__((visibility("default")))
int falkana_vk_register_custom_shader_v1(std::uint64_t program_id,
    const void* vertex_spirv, std::size_t vertex_size,
    const void* fragment_spirv, std::size_t fragment_size);

int falkana_vk_load_sprite_shaders_v1(const void* vertex_bytes, std::size_t vertex_size,
    const void* fragment_bytes, std::size_t fragment_size);

// Submits ordered quads with optional captured Cocos stencil state. Positions must be normalized device coordinates.
__attribute__((visibility("default")))
int falkana_vk_render_sprites_v1(const FalkanaVkSpriteV1* sprites, std::size_t sprite_count);

// One ordered command stream: draw_kind 0 is a quad; draw_kind 1 is an indexed triangle.
// Both kinds are recorded into the same render pass, command buffer and present.
__attribute__((visibility("default")))
int falkana_vk_render_draws_v1(const FalkanaVkSpriteV1* draws, std::size_t draw_count);

// Indexed triangle meshes for Cocos grid/tiled-grid geometry. Indices are
// 16-bit and each mesh range must contain complete triangles. The backend
// widens indices into its reusable UINT32 GPU index buffer and submits the
// original vertex/index topology with vkCmdDrawIndexed (no triangle expansion).
__attribute__((visibility("default")))
int falkana_vk_render_meshes_v1(const FalkanaVkVertexV1* vertices, std::size_t vertex_count,
    const std::uint16_t* indices, std::size_t index_count,
    const FalkanaVkMeshV1* meshes, std::size_t mesh_count);

// Creates a Vulkan color-attachment + sampled-image target. The target is a normal
// texture generation and can be sampled by subsequent sprite draws.
__attribute__((visibility("default")))
int falkana_vk_create_render_target_v1(std::uint64_t generation, std::uint32_t width,
    std::uint32_t height);

// Renders an ordered draw stream into an offscreen Vulkan target; it does not present.
__attribute__((visibility("default")))
int falkana_vk_render_to_target_v1(std::uint64_t generation,
    const FalkanaVkSpriteV1* draws, std::size_t draw_count);

__attribute__((visibility("default")))
int falkana_vk_destroy_render_target_v1(std::uint64_t generation);

// Uploads a tightly packed RGBA8 texture after the Vulkan device is ready.
// Returns 1 only when the image and device-local memory are created and populated.
__attribute__((visibility("default")))
int falkana_vk_upload_rgba8_texture_v1(std::uint64_t generation, std::uint32_t width,
    std::uint32_t height, const void* pixels, std::size_t byte_count);
}
