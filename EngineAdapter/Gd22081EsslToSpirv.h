#pragma once

#include "Gd22081SpirvAxslcWriter.h"

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace falkana::shader
{
struct ReflectedDescriptor
{
    std::string name;
    uint32_t set{0};
    uint32_t binding{0};
    uint32_t descriptorType{0};
    uint32_t count{1};
    uint32_t blockSize{0};
    uint32_t imageDimension{0};
};

struct ReflectedInput
{
    std::string name;
    int32_t location{-1};
    uint32_t format{0};
};

struct CompiledEsslShader
{
    std::vector<uint32_t> spirv;
    std::vector<ReflectedDescriptor> descriptors;
    std::vector<ReflectedInput> inputs;
    StageReflection axslcReflection;
    std::vector<uint8_t> axslcArchive;
};

// Vulkan 1.1 path: accepts Vulkan-compatible GLSL ES (minimum #version 310 es).
// Legacy GLES 2.0 / ESSL 100 source must first pass through the GLES compatibility
// source rewriter; it is deliberately rejected here rather than silently miscompiled.
bool compileEsslToSpirv(std::string_view source,
                        uint32_t stageFourCC,
                        CompiledEsslShader& output,
                        std::string& diagnostics);
}  // namespace falkana::shader
