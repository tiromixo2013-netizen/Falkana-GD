#include "Gd22081EsslToSpirv.h"

#include <axmol/rhi/axslc-spec.h>

#include <SPIRV/GlslangToSpv.h>
#include <glslang/Public/ResourceLimits.h>
#include <glslang/Public/ShaderLang.h>
#include <spirv-tools/libspirv.hpp>
#include <spirv_reflect.h>

#include <algorithm>
#include <cctype>
#include <climits>
#include <mutex>
#include <sstream>
#include <utility>

namespace falkana::shader
{
namespace
{
class GlslangProcess
{
public:
    GlslangProcess() : initialized(glslang::InitializeProcess()) {}
    ~GlslangProcess()
    {
        if (initialized)
            glslang::FinalizeProcess();
    }
    bool initialized;
};

bool ensureGlslang(std::string& diagnostics)
{
    static GlslangProcess process;
    if (!process.initialized)
    {
        diagnostics = "glslang::InitializeProcess failed.";
        return false;
    }
    return true;
}

EShLanguage toGlslangStage(uint32_t stageFourCC)
{
    switch (stageFourCC)
    {
    case SC_STAGE_VERTEX:
        return EShLangVertex;
    case SC_STAGE_FRAGMENT:
        return EShLangFragment;
    case SC_STAGE_COMPUTE:
        return EShLangCompute;
    default:
        return EShLangCount;
    }
}

bool isVulkanEssl310OrNewer(std::string_view source, std::string& diagnostics)
{
    const auto versionPos = source.find("#version");
    if (versionPos == std::string_view::npos)
    {
        diagnostics = "Vulkan shader source must declare #version 310 es or newer.";
        return false;
    }

    size_t cursor = versionPos + 8;
    while (cursor < source.size() && std::isspace(static_cast<unsigned char>(source[cursor])))
        ++cursor;

    unsigned version = 0;
    bool hasDigits = false;
    while (cursor < source.size() && std::isdigit(static_cast<unsigned char>(source[cursor])))
    {
        hasDigits = true;
        version = version * 10 + static_cast<unsigned>(source[cursor] - '0');
        ++cursor;
    }

    if (!hasDigits || version < 310)
    {
        diagnostics =
            "ESSL 100/300 is not Vulkan GLSL. Run the legacy GLES source compatibility rewrite first.";
        return false;
    }
    return true;
}

std::string stageName(EShLanguage stage)
{
    switch (stage)
    {
    case EShLangVertex: return "vertex";
    case EShLangFragment: return "fragment";
    case EShLangCompute: return "compute";
    default: return "unknown";
    }
}
}  // namespace

bool compileEsslToSpirv(std::string_view source,
                        uint32_t stageFourCC,
                        CompiledEsslShader& output,
                        std::string& diagnostics)
{
    output = {};
    diagnostics.clear();

    const auto stage = toGlslangStage(stageFourCC);
    if (stage == EShLangCount)
    {
        diagnostics = "Unsupported shader stage fourCC.";
        return false;
    }
    if (source.empty())
    {
        diagnostics = "Shader source is empty.";
        return false;
    }
    if (!isVulkanEssl310OrNewer(source, diagnostics) || !ensureGlslang(diagnostics))
        return false;

    if (source.size() > static_cast<size_t>(INT_MAX))
    {
        diagnostics = "Shader source exceeds glslang's input length limit.";
        return false;
    }
    const char* sourceText = source.data();
    const int sourceLength = static_cast<int>(source.size());

    glslang::TShader shader(stage);
    shader.setStringsWithLengths(&sourceText, &sourceLength, 1);
    shader.setEnvInput(glslang::EShSourceGlsl, stage, glslang::EShClientVulkan, 100);
    shader.setEnvClient(glslang::EShClientVulkan, glslang::EShTargetVulkan_1_1);
    shader.setEnvTarget(glslang::EShTargetSpv, glslang::EShTargetSpv_1_3);
    shader.setAutoMapBindings(true);
    shader.setAutoMapLocations(true);

    const auto messages = static_cast<EShMessages>(EShMsgSpvRules | EShMsgVulkanRules);
    if (!shader.parse(GetDefaultResources(), 310, EEsProfile, false, false, messages))
    {
        diagnostics = shader.getInfoLog();
        if (shader.getInfoDebugLog() && *shader.getInfoDebugLog())
            diagnostics += std::string("\n") + shader.getInfoDebugLog();
        return false;
    }

    glslang::TProgram program;
    program.addShader(&shader);
    if (!program.link(messages))
    {
        diagnostics = program.getInfoLog();
        if (program.getInfoDebugLog() && *program.getInfoDebugLog())
            diagnostics += std::string("\n") + program.getInfoDebugLog();
        return false;
    }

    const auto* intermediate = program.getIntermediate(stage);
    if (!intermediate)
    {
        diagnostics = "glslang produced no intermediate representation for " + stageName(stage) + " stage.";
        return false;
    }

    glslang::SpvOptions spvOptions{};
    spvOptions.generateDebugInfo = false;
    spvOptions.disableOptimizer = true;
    spvOptions.validate = false;
    glslang::GlslangToSpv(*intermediate, output.spirv, &spvOptions);
    if (output.spirv.empty())
    {
        diagnostics = "glslang returned an empty SPIR-V module.";
        return false;
    }

    std::string validationMessages;
    spvtools::SpirvTools validator(SPV_ENV_VULKAN_1_1);
    validator.SetMessageConsumer([&validationMessages](spv_message_level_t, const char*,
                                                       const spv_position_t& position, const char* message) {
        std::ostringstream stream;
        stream << "SPIR-V validation at word " << position.index << ": " << message;
        validationMessages += stream.str() + "\n";
    });
    if (!validator.Validate(output.spirv))
    {
        diagnostics = validationMessages.empty() ? "SPIRV-Tools rejected the generated Vulkan 1.1 module."
                                                 : validationMessages;
        output = {};
        return false;
    }

    SpvReflectShaderModule reflectModule{};
    const auto reflectResult = spvReflectCreateShaderModule(
        output.spirv.size() * sizeof(uint32_t), output.spirv.data(), &reflectModule);
    if (reflectResult != SPV_REFLECT_RESULT_SUCCESS)
    {
        diagnostics = "SPIRV-Reflect could not parse the validated SPIR-V module (error " +
                      std::to_string(static_cast<int>(reflectResult)) + ").";
        output = {};
        return false;
    }

    uint32_t descriptorCount = 0;
    auto result = spvReflectEnumerateDescriptorBindings(&reflectModule, &descriptorCount, nullptr);
    if (result == SPV_REFLECT_RESULT_SUCCESS && descriptorCount)
    {
        std::vector<SpvReflectDescriptorBinding*> bindings(descriptorCount);
        result = spvReflectEnumerateDescriptorBindings(&reflectModule, &descriptorCount, bindings.data());
        if (result == SPV_REFLECT_RESULT_SUCCESS)
        {
            output.descriptors.reserve(descriptorCount);
            for (const auto* binding : bindings)
            {
                ReflectedDescriptor item;
                item.name = binding->name ? binding->name : "";
                item.set = binding->set;
                item.binding = binding->binding;
                item.descriptorType = static_cast<uint32_t>(binding->descriptor_type);
                item.count = binding->count;
                item.blockSize = binding->block.size;
                item.imageDimension = static_cast<uint32_t>(binding->image.dim);
                output.descriptors.emplace_back(std::move(item));
            }
        }
    }

    uint32_t inputCount = 0;
    auto inputResult = spvReflectEnumerateInputVariables(&reflectModule, &inputCount, nullptr);
    if (inputResult == SPV_REFLECT_RESULT_SUCCESS && inputCount)
    {
        std::vector<SpvReflectInterfaceVariable*> inputs(inputCount);
        inputResult = spvReflectEnumerateInputVariables(&reflectModule, &inputCount, inputs.data());
        if (inputResult == SPV_REFLECT_RESULT_SUCCESS)
        {
            output.inputs.reserve(inputCount);
            for (const auto* input : inputs)
            {
                if (input->decoration_flags & SPV_REFLECT_DECORATION_BUILT_IN)
                    continue;
                output.inputs.push_back(ReflectedInput{
                    input->name ? input->name : "",
                    input->location <= static_cast<uint32_t>(INT32_MAX)
                        ? static_cast<int32_t>(input->location)
                        : -1,
                    static_cast<uint32_t>(input->format),
                });
            }
        }
    }

    spvReflectDestroyShaderModule(&reflectModule);
    if (result != SPV_REFLECT_RESULT_SUCCESS || inputResult != SPV_REFLECT_RESULT_SUCCESS)
    {
        diagnostics = "SPIRV-Reflect failed while enumerating descriptor bindings or stage inputs.";
        output = {};
        return false;
    }

    return true;
}
}  // namespace falkana::shader
