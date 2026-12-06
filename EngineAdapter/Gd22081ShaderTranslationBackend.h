#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace falkana::gd22081 {

enum class GdShaderStage : std::uint8_t { Vertex, Fragment };

struct GdShaderCompileInput {
    GdShaderStage stage{};
    std::vector<std::string_view> sourceFragments;
};

struct GdGles2ResourceLimits {
    int maxVertexAttribs{8};
    int maxVertexUniformVectors{128};
    int maxVaryingVectors{8};
    int maxVertexTextureImageUnits{0};
    int maxCombinedTextureImageUnits{8};
    int maxTextureImageUnits{8};
    int maxFragmentUniformVectors{16};
    int maxDrawBuffers{1};
    int maxDualSourceDrawBuffers{1};
    bool oesStandardDerivatives{false};
    bool oesEglImageExternal{false};
};

struct GdSpirvModule {
    bool success{false};
    std::vector<std::uint32_t> words;
    std::string diagnostics;
};

class IGlesToVulkanSpirvTranslator {
public:
    virtual ~IGlesToVulkanSpirvTranslator() = default;
    virtual GdSpirvModule translate(const GdShaderCompileInput& input) = 0;
};

class AngleGlesToSpirvTranslator final : public IGlesToVulkanSpirvTranslator {
public:
    explicit AngleGlesToSpirvTranslator(GdGles2ResourceLimits limits = {});
    GdSpirvModule translate(const GdShaderCompileInput& input) override;

private:
    GdGles2ResourceLimits limits_;
};

} // namespace falkana::gd22081
