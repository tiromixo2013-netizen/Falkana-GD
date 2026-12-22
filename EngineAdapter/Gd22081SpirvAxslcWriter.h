#pragma once

#include <axmol/rhi/axslc-spec.h>

#include <cstdint>
#include <string>
#include <vector>

namespace falkana::shader
{
struct UniformBlockReflection
{
    axslc::sc_refl_uniformbuffer block{};
    std::vector<axslc::sc_refl_uniformbuffer_member> members;
};

struct StageReflection
{
    axslc::sc_chunk_refl header{};
    std::vector<axslc::sc_refl_input> inputs;
    std::vector<UniformBlockReflection> uniformBlocks;
    std::vector<axslc::sc_refl_texture> textures;
    std::vector<axslc::sc_refl_sampler> samplers;
    std::vector<axslc::sc_refl_texture> storageImages;
    std::vector<axslc::sc_refl_buffer> storageBuffers;
};

// Produces one-target AXSLC 4.x archive for Axmol's Vulkan SPIR-V backend.
// Reflection must already be normalized to Axmol's SCType/descriptor conventions.
bool buildSpirvAxslcArchive(uint32_t stageFourCC,
                            const std::vector<uint32_t>& spirvWords,
                            const StageReflection& reflection,
                            std::vector<uint8_t>& archive,
                            std::string& error);
}  // namespace falkana::shader
