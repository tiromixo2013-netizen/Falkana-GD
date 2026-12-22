#include "Gd22081EsslToSpirv.h"

#include <axmol/rhi/axslc-spec.h>

#include <SPIRV/GlslangToSpv.h>
#include <glslang/Public/ResourceLimits.h>
#include <glslang/Public/ShaderLang.h>
#include <spirv-tools/libspirv.hpp>
#include <spirv_reflect.h>

#include <algorithm>
#include <cstring>
#include <limits>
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

bool rewriteLegacyEssl(std::string_view source, EShLanguage stage, std::string& rewritten, std::string& diagnostics)
{
    const auto versionPos = source.find("#version");
    if (versionPos == std::string_view::npos)
    {
        diagnostics = "Legacy ESSL source must declare #version 100 or #version 300 es.";
        return false;
    }
    const auto lineEnd = source.find('\n', versionPos);
    const auto versionLine = source.substr(versionPos, lineEnd == std::string_view::npos ? source.size() - versionPos : lineEnd - versionPos);
    const bool legacy100 = versionLine.find("100") != std::string_view::npos;
    const bool legacy300 = versionLine.find("300") != std::string_view::npos;
    if (!legacy100 && !legacy300)
    {
        diagnostics = "Only ESSL 100/300 legacy source is handled by this compatibility rewrite.";
        return false;
    }

    rewritten.assign(source);
    const auto versionEnd = lineEnd == std::string_view::npos ? rewritten.size() : lineEnd;
    rewritten.replace(versionPos, versionEnd - versionPos, "#version 310 es");

    // Token-aware replacements: comments and quoted strings are copied unchanged.
    std::string body;
    body.reserve(rewritten.size() + 96);
    bool lineComment = false, blockComment = false;
    for (size_t i = 0; i < rewritten.size();)
    {
        if (lineComment) { char ch = rewritten[i++]; body += ch; if (ch == '\n') lineComment = false; continue; }
        if (blockComment) { if (i + 1 < rewritten.size() && rewritten[i] == '*' && rewritten[i + 1] == '/') { body += "*/"; i += 2; blockComment = false; } else body += rewritten[i++]; continue; }
        if (i + 1 < rewritten.size() && rewritten[i] == '/' && rewritten[i + 1] == '/') { body += "//"; i += 2; lineComment = true; continue; }
        if (i + 1 < rewritten.size() && rewritten[i] == '/' && rewritten[i + 1] == '*') { body += "/*"; i += 2; blockComment = true; continue; }
        if (rewritten[i] == '"' || rewritten[i] == '\'') { const char quote = rewritten[i]; body += rewritten[i++]; while (i < rewritten.size()) { char ch = rewritten[i++]; body += ch; if (ch == '\\' && i < rewritten.size()) body += rewritten[i++]; else if (ch == quote) break; } continue; }
        const unsigned char ch = static_cast<unsigned char>(rewritten[i]);
        if (std::isalpha(ch) || ch == '_')
        {
            const size_t begin = i++;
            while (i < rewritten.size()) { const unsigned char next = static_cast<unsigned char>(rewritten[i]); if (!std::isalnum(next) && next != '_') break; ++i; }
            const std::string_view token(rewritten.data() + begin, i - begin);
            if (token == "attribute" && stage == EShLangVertex) body += "in";
            else if (token == "varying") body += stage == EShLangVertex ? "out" : "in";
            else if (token == "texture2D" || token == "textureCube") body += "texture";
            else if (token == "gl_FragColor" && stage == EShLangFragment) body += "falkanaFragColor";
            else if (token == "gl_FragData") { diagnostics = "gl_FragData requires multiple explicit Vulkan fragment outputs and is not supported by this rewrite."; return false; }
            else body.append(token);
            continue;
        }
        body += rewritten[i++];
    }
    rewritten.swap(body);
    if (stage == EShLangFragment && rewritten.find("falkanaFragColor") != std::string::npos)
    {
        const auto end = rewritten.find('\n');
        rewritten.insert(end == std::string::npos ? rewritten.size() : end + 1,
                         "layout(location = 0) out vec4 falkanaFragColor;\n");
    }
    return true;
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

bool copyAxslcName(char (&destination)[SC_NAME_LEN], const char* source, std::string& error)
{
    if (!source || !*source)
    {
        error = "SPIR-V reflection contains an unnamed resource.";
        return false;
    }
    const size_t length = std::strlen(source);
    if (length >= sizeof(destination))
    {
        error = "Reflected name exceeds Axmol's 31-character AXSLC name limit: " + std::string(source);
        return false;
    }
    std::memcpy(destination, source, length + 1);
    return true;
}

bool mapScalarType(const SpvReflectNumericTraits& numeric,
                   const SpvReflectTypeDescription* type,
                   uint16_t& result,
                   std::string& error)
{
    if (!type)
    {
        error = "SPIR-V reflection omitted a resource type description.";
        return false;
    }

    const bool isFloat = (type->type_flags & SPV_REFLECT_TYPE_FLAG_FLOAT) != 0;
    const bool isInt = (type->type_flags & SPV_REFLECT_TYPE_FLAG_INT) != 0;
    const uint32_t width = numeric.scalar.width;
    const uint32_t columns = numeric.matrix.column_count;
    const uint32_t rows = numeric.matrix.row_count;
    const uint32_t components = std::max(1u, numeric.vector.component_count);

    if (isFloat && columns > 1)
    {
        if (width == 32 && columns == 4 && rows == 4) result = axslc::SC_TYPE_MAT4;
        else if (width == 32 && columns == 3 && rows == 3) result = axslc::SC_TYPE_MAT3;
        else
        {
            error = "Axmol reflection cannot represent this matrix type.";
            return false;
        }
        return true;
    }

    if (components < 1 || components > 4)
    {
        error = "Axmol reflection cannot represent a scalar/vector wider than vec4.";
        return false;
    }

    if (isFloat && width == 32)
        result = static_cast<uint16_t>(axslc::SC_TYPE_FLOAT4 - (components - 1));
    else if (isFloat && width == 16)
        result = static_cast<uint16_t>(axslc::SC_TYPE_HALF4 - (components - 1));
    else if (isInt && width == 32 && numeric.scalar.signedness)
        result = static_cast<uint16_t>(axslc::SC_TYPE_INT4 - (components - 1));
    else
    {
        error = "Axmol SCType has no lossless representation for this reflected scalar type.";
        return false;
    }
    return true;
}

bool reflectedArraySize(const SpvReflectArrayTraits& array, uint16_t& count, std::string& error)
{
    uint64_t total = 1;
    for (uint32_t i = 0; i < array.dims_count; ++i)
    {
        if (array.dims[i] == 0)
        {
            error = "Runtime-sized or specialization-sized arrays are not supported by this AXSLC reflection path.";
            return false;
        }
        total *= array.dims[i];
        if (total > UINT16_MAX)
        {
            error = "Reflected array count exceeds Axmol's 16-bit AXSLC field.";
            return false;
        }
    }
    count = static_cast<uint16_t>(total);
    return true;
}

bool buildAxslcReflection(const SpvReflectShaderModule& module,
                          uint32_t stageFourCC,
                          StageReflection& reflection,
                          std::string& error)
{
    reflection = {};
    std::memcpy(reflection.header.name, "FalkanaSPIRV", sizeof("FalkanaSPIRV"));
    if (stageFourCC == SC_STAGE_COMPUTE && module.entry_point_count)
    {
        const auto& local = module.entry_points[0].local_size;
        reflection.header.compute_local_size[0] = static_cast<uint16_t>(local.x);
        reflection.header.compute_local_size[1] = static_cast<uint16_t>(local.y);
        reflection.header.compute_local_size[2] = static_cast<uint16_t>(local.z);
    }

    uint32_t inputCount = 0;
    auto result = spvReflectEnumerateInputVariables(&module, &inputCount, nullptr);
    if (result != SPV_REFLECT_RESULT_SUCCESS)
    {
        error = "SPIRV-Reflect failed to count stage inputs.";
        return false;
    }
    std::vector<SpvReflectInterfaceVariable*> inputs(inputCount);
    if (inputCount && spvReflectEnumerateInputVariables(&module, &inputCount, inputs.data()) != SPV_REFLECT_RESULT_SUCCESS)
    {
        error = "SPIRV-Reflect failed to enumerate stage inputs.";
        return false;
    }
    for (const auto* input : inputs)
    {
        if (input->decoration_flags & SPV_REFLECT_DECORATION_BUILT_IN)
            continue;
        if (input->location > static_cast<uint32_t>(INT32_MAX))
        {
            error = "Vertex input location exceeds Axmol's signed location field.";
            return false;
        }
        axslc::sc_refl_input item{};
        if (!copyAxslcName(item.name, input->name, error))
            return false;

        const char* semantic = input->name;
        if (std::strcmp(input->name, "a_position") == 0 || std::strcmp(input->name, "position") == 0)
            semantic = "POSITION";
        else if (std::strcmp(input->name, "a_color") == 0 || std::strcmp(input->name, "color") == 0)
            semantic = "COLOR";
        else if (std::strcmp(input->name, "a_texCoord") == 0 || std::strcmp(input->name, "a_texCoord0") == 0 ||
                 std::strcmp(input->name, "texCoord") == 0)
            semantic = "TEXCOORD";
        const size_t semanticLength = std::strlen(semantic);
        if (semanticLength >= sizeof(item.semantic))
        {
            error = "Vertex semantic exceeds Axmol's AXSLC name limit.";
            return false;
        }
        std::memcpy(item.semantic, semantic, semanticLength + 1);
        item.location = static_cast<int32_t>(input->location);
        item.semantic_index = 0;
        if (!mapScalarType(input->type_description ? input->type_description->traits.numeric : input->numeric,
                           input->type_description, item.var_type, error))
            return false;
        reflection.inputs.push_back(item);
    }

    uint32_t descriptorCount = 0;
    result = spvReflectEnumerateDescriptorBindings(&module, &descriptorCount, nullptr);
    if (result != SPV_REFLECT_RESULT_SUCCESS)
    {
        error = "SPIRV-Reflect failed to count descriptor bindings.";
        return false;
    }
    std::vector<SpvReflectDescriptorBinding*> bindings(descriptorCount);
    if (descriptorCount &&
        spvReflectEnumerateDescriptorBindings(&module, &descriptorCount, bindings.data()) != SPV_REFLECT_RESULT_SUCCESS)
    {
        error = "SPIRV-Reflect failed to enumerate descriptor bindings.";
        return false;
    }

    for (const auto* binding : bindings)
    {
        if (binding->set != 0)
        {
            error = "This bridge revision supports descriptor set 0 only; refusing to emit ambiguous Axmol binding metadata.";
            return false;
        }
        if (binding->binding > static_cast<uint32_t>(INT32_MAX) || binding->count > UINT16_MAX)
        {
            error = "Descriptor binding or array count exceeds Axmol's AXSLC field limits.";
            return false;
        }

        if (binding->descriptor_type == SPV_REFLECT_DESCRIPTOR_TYPE_UNIFORM_BUFFER)
        {
            UniformBlockReflection block{};
            if (!copyAxslcName(block.block.name, binding->name, error))
                return false;
            block.block.binding = static_cast<int32_t>(binding->binding);
            block.block.size_bytes = binding->block.size;
            block.block.array_size = 1;
            if (binding->block.member_count > UINT16_MAX)
            {
                error = "Uniform block has more members than Axmol's AXSLC format can represent.";
                return false;
            }
            block.block.num_members = static_cast<uint16_t>(binding->block.member_count);
            block.members.reserve(binding->block.member_count);
            for (uint32_t i = 0; i < binding->block.member_count; ++i)
            {
                const auto& source = binding->block.members[i];
                axslc::sc_refl_ub_member member{};
                if (!copyAxslcName(member.name, source.name, error))
                    return false;
                if (source.offset > static_cast<uint32_t>(INT32_MAX))
                {
                    error = "Uniform member byte offset exceeds Axmol's signed field.";
                    return false;
                }
                member.offset = static_cast<int32_t>(source.offset);
                member.size_bytes = source.padded_size ? source.padded_size : source.size;
                if (!reflectedArraySize(source.array, member.array_size, error))
                    return false;
                if (!mapScalarType(source.numeric, source.type_description, member.var_type, error))
                    return false;
                block.members.push_back(member);
            }
            reflection.uniformBlocks.push_back(std::move(block));
        }
        else if (binding->descriptor_type == SPV_REFLECT_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER ||
                 binding->descriptor_type == SPV_REFLECT_DESCRIPTOR_TYPE_SAMPLED_IMAGE)
        {
            axslc::sc_refl_texture texture{};
            if (!copyAxslcName(texture.name, binding->name, error))
                return false;
            texture.binding = static_cast<int32_t>(binding->binding);
            texture.descriptor_set = static_cast<uint16_t>(binding->set);
            texture.image_dim = static_cast<uint8_t>(binding->image.dim);
            texture.multisample = binding->image.ms != 0;
            texture.arrayed = binding->image.arrayed != 0;
            texture.count = static_cast<uint16_t>(binding->count);
            texture.sampler_ref = axslc::kInvalidTextureSamplerRef;
            reflection.textures.push_back(texture);
        }
        else if (binding->descriptor_type == SPV_REFLECT_DESCRIPTOR_TYPE_STORAGE_IMAGE)
        {
            axslc::sc_refl_texture image{};
            if (!copyAxslcName(image.name, binding->name, error))
                return false;
            image.binding = static_cast<int32_t>(binding->binding);
            image.descriptor_set = static_cast<uint16_t>(binding->set);
            image.image_dim = static_cast<uint8_t>(binding->image.dim);
            image.multisample = binding->image.ms != 0;
            image.arrayed = binding->image.arrayed != 0;
            image.count = static_cast<uint16_t>(binding->count);
            image.sampler_ref = axslc::kInvalidTextureSamplerRef;
            reflection.storageImages.push_back(image);
        }
        else if (binding->descriptor_type == SPV_REFLECT_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        {
            axslc::sc_refl_buffer buffer{};
            if (!copyAxslcName(buffer.name, binding->name, error))
                return false;
            buffer.binding = static_cast<int32_t>(binding->binding);
            buffer.size_bytes = binding->block.size;
            buffer.array_stride = binding->block.type_description
                                      ? binding->block.type_description->traits.array.stride : 0;
            buffer.descriptor_set = static_cast<uint16_t>(binding->set);
            buffer.access = axslc::SC_BUFFER_ACCESS_READ_WRITE;
            reflection.storageBuffers.push_back(buffer);
        }
        else
        {
            error = "Unsupported SPIR-V descriptor type for Axmol AXSLC reflection (type " +
                    std::to_string(static_cast<uint32_t>(binding->descriptor_type)) + ").";
            return false;
        }
    }
    return true;
}

}  // namespace

bool compileEsslToSpirv(std::string_view source,
                        uint32_t stageFourCC,
                        CompiledEsslShader& output,
                        std::string& diagnostics)
{
    // glslang's process-wide initialization and parser state are not safe for
    // concurrent entry from the engine's worker threads. Serialize the full
    // compile/reflect/archive transaction until the upstream toolchain offers
    // an isolated per-thread process context.
    static std::mutex glslangCompileMutex;
    std::lock_guard<std::mutex> compileLock(glslangCompileMutex);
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
    std::string rewrittenSource;
    if (!isVulkanEssl310OrNewer(source, diagnostics))
    {
        diagnostics.clear();
        if (!rewriteLegacyEssl(source, stage, rewrittenSource, diagnostics))
            return false;
        source = rewrittenSource;
    }
    if (!ensureGlslang(diagnostics))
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

    if (!buildAxslcReflection(reflectModule, stageFourCC, output.axslcReflection, diagnostics))
    {
        spvReflectDestroyShaderModule(&reflectModule);
        output = {};
        return false;
    }

    spvReflectDestroyShaderModule(&reflectModule);
    if (result != SPV_REFLECT_RESULT_SUCCESS || inputResult != SPV_REFLECT_RESULT_SUCCESS)
    {
        diagnostics = "SPIRV-Reflect failed while enumerating descriptor bindings or stage inputs.";
        output = {};
        return false;
    }

    if (!buildSpirvAxslcArchive(stageFourCC, output.spirv, output.axslcReflection,
                                output.axslcArchive, diagnostics))
    {
        output = {};
        return false;
    }

    return true;
}
}  // namespace falkana::shader
