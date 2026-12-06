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
    GdSpirvModule translate(const GdShaderCompileInput& input) override;
};

} // namespace falkana::gd22081
