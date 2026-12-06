#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace falkana::gd22081 {

enum class GdShaderStage : std::uint8_t { Vertex, Fragment };

struct GdShaderCompileInput {
    GdShaderStage stage{};
    std::string_view source;
    std::string entryPoint{"main"};
};

struct GdShaderTranslation {
    bool success{false};
    std::string vulkanGlsl;
    std::string diagnostics;
};

// Implement with ANGLE's GLSL ES frontend configured for Vulkan output.
// This interface intentionally does not claim that ANGLE's first output is
// SPIR-V: ANGLE's Vulkan path performs link-time patching and then invokes
// glslang for SPIR-V generation.
class IGlesToVulkanGlslTranslator {
public:
    virtual ~IGlesToVulkanGlslTranslator() = default;
    virtual GdShaderTranslation translate(const GdShaderCompileInput& input) = 0;
};

struct GdSpirvCompileInput {
    GdShaderStage stage{};
    std::string_view vulkanGlsl;
    std::string entryPoint{"main"};
};

struct GdSpirvModule {
    bool success{false};
    std::vector<std::uint32_t> words;
    std::string diagnostics;
};

// Implement with glslang's Vulkan SPIR-V frontend. The implementation must
// validate the module and preserve stage/entry-point identity.
class IVulkanGlslToSpirvCompiler {
public:
    virtual ~IVulkanGlslToSpirvCompiler() = default;
    virtual GdSpirvModule compile(const GdSpirvCompileInput& input) = 0;
};

} // namespace falkana::gd22081
