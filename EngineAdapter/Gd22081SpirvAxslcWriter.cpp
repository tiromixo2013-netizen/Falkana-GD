#include "Gd22081SpirvAxslcWriter.h"

#include <algorithm>
#include <climits>
#include <cstring>
#include <limits>
#include <type_traits>

namespace falkana::shader
{
static_assert(sizeof(axslc::sc_chunk) == 8);
static_assert(sizeof(axslc::sc_target_entry) == 12);
static_assert(sizeof(axslc::sc_chunk_refl) == 66);
static_assert(sizeof(axslc::sc_refl_input) == 72);
static_assert(sizeof(axslc::sc_refl_ub) == 44);
static_assert(sizeof(axslc::sc_refl_ub_member) == 44);
static_assert(sizeof(axslc::sc_refl_texture) == 44);
static_assert(sizeof(axslc::sc_refl_sampler) == 44);
static_assert(sizeof(axslc::sc_refl_buffer) == 48);

namespace
{
template <typename T>
bool appendPod(std::vector<uint8_t>& out, const T& value)
{
    static_assert(std::is_trivially_copyable_v<T>);
    if (out.size() > out.max_size() - sizeof(T))
        return false;
    const auto* first = reinterpret_cast<const uint8_t*>(&value);
    out.insert(out.end(), first, first + sizeof(T));
    return true;
}

bool appendBytes(std::vector<uint8_t>& out, const void* data, size_t size)
{
    if (size == 0)
        return true;
    if (!data || size > out.max_size() - out.size())
        return false;
    const auto* first = static_cast<const uint8_t*>(data);
    out.insert(out.end(), first, first + size);
    return true;
}

bool patchU32(std::vector<uint8_t>& out, size_t offset, uint32_t value)
{
    if (offset > out.size() || out.size() - offset < sizeof(value))
        return false;
    std::memcpy(out.data() + offset, &value, sizeof(value));
    return true;
}

bool fitsU32(size_t value)
{
    return value <= std::numeric_limits<uint32_t>::max();
}

template <typename T>
bool appendVector(std::vector<uint8_t>& out, const std::vector<T>& values)
{
    static_assert(std::is_trivially_copyable_v<T>);
    if (values.size() > (out.max_size() - out.size()) / sizeof(T))
        return false;
    return appendBytes(out, values.data(), values.size() * sizeof(T));
}
}  // namespace

bool buildSpirvAxslcArchive(uint32_t stageFourCC,
                            const std::vector<uint32_t>& spirvWords,
                            const StageReflection& reflection,
                            std::vector<uint8_t>& archive,
                            std::string& error)
{
    using namespace axslc;

    archive.clear();
    error.clear();

    if (stageFourCC != SC_STAGE_VERTEX && stageFourCC != SC_STAGE_FRAGMENT &&
        stageFourCC != SC_STAGE_COMPUTE)
    {
        error = "Unsupported AXSLC shader stage fourCC.";
        return false;
    }
    if (spirvWords.empty() || spirvWords.size() > static_cast<size_t>(INT32_MAX) / sizeof(uint32_t))
    {
        error = "SPIR-V payload is empty or exceeds Axmol's signed code-length limit.";
        return false;
    }
    if (reflection.inputs.size() > UINT32_MAX || reflection.textures.size() > UINT32_MAX ||
        reflection.samplers.size() > UINT32_MAX || reflection.uniformBlocks.size() > UINT32_MAX ||
        reflection.storageImages.size() > UINT32_MAX || reflection.storageBuffers.size() > UINT32_MAX)
    {
        error = "Reflection entry count exceeds AXSLC limits.";
        return false;
    }

    // Axmol's binary reader consumes native little-endian packed AXSLC records.
    const uint16_t endianProbe = 1;
    if (*reinterpret_cast<const uint8_t*>(&endianProbe) != 1)
    {
        error = "AXSLC writer currently requires a little-endian target.";
        return false;
    }

    sc_chunk_refl refl = reflection.header;
    refl.num_inputs = static_cast<uint32_t>(reflection.inputs.size());
    refl.num_textures = static_cast<uint32_t>(reflection.textures.size());
    refl.num_samplers = static_cast<uint32_t>(reflection.samplers.size());
    refl.num_uniform_buffers = static_cast<uint32_t>(reflection.uniformBlocks.size());
    refl.num_storage_images = static_cast<uint32_t>(reflection.storageImages.size());
    refl.num_storage_buffers = static_cast<uint32_t>(reflection.storageBuffers.size());

    std::vector<uint8_t> reflBytes;
    if (!appendPod(reflBytes, refl) || !appendVector(reflBytes, reflection.inputs))
    {
        error = "Unable to serialize reflection header or vertex inputs.";
        return false;
    }

    for (const auto& uniformBlock : reflection.uniformBlocks)
    {
        if (uniformBlock.members.size() > UINT16_MAX ||
            uniformBlock.block.num_members != uniformBlock.members.size())
        {
            error = "Uniform block member count does not match its serialized members.";
            return false;
        }
        if (!appendPod(reflBytes, uniformBlock.block) || !appendVector(reflBytes, uniformBlock.members))
        {
            error = "Unable to serialize uniform block reflection.";
            return false;
        }
    }

    if (!appendVector(reflBytes, reflection.textures) ||
        !appendVector(reflBytes, reflection.samplers) ||
        !appendVector(reflBytes, reflection.storageImages) ||
        !appendVector(reflBytes, reflection.storageBuffers) ||
        !fitsU32(reflBytes.size()))
    {
        error = "Unable to serialize AXSLC reflection arrays or reflection size overflowed.";
        return false;
    }

    const size_t stageOffset = sizeof(uint32_t) * 2 + sizeof(sc_chunk) + sizeof(sc_target_entry);
    if (!fitsU32(stageOffset))
    {
        error = "AXSLC stage offset overflowed.";
        return false;
    }

    archive.reserve(stageOffset + 16 + spirvWords.size() * sizeof(uint32_t) + reflBytes.size());

    const uint32_t magic = SC_CHUNK;
    const uint32_t totalSizePlaceholder = 0;
    sc_chunk header{};
    header.major = SC_ABI_MAJOR;
    header.minor = 0;
    header.patch = 0;
    header.num_targets = 1;

    sc_target_entry target{};
    target.lang = static_cast<uint32_t>(SHADER_LANG_SPIRV);
    target.profile_ver = 100;  // Axmol GraphicsCore Vulkan SPIR-V profile.
    target.offset = static_cast<uint32_t>(stageOffset);

    if (!appendPod(archive, magic) || !appendPod(archive, totalSizePlaceholder) ||
        !appendPod(archive, header) || !appendPod(archive, target))
    {
        error = "Unable to write AXSLC archive header.";
        archive.clear();
        return false;
    }

    const size_t stageStart = archive.size();
    const uint32_t stageMagic = SC_CHUNK_STAG;
    const uint32_t stageSizePlaceholder = 0;
    const uint32_t codeMagic = SC_CHUNK_CODE;
    const int32_t codeSize = static_cast<int32_t>(spirvWords.size() * sizeof(uint32_t));
    const uint32_t reflMagic = SC_CHUNK_REFL;
    const uint32_t reflSize = static_cast<uint32_t>(reflBytes.size());

    if (!appendPod(archive, stageMagic) || !appendPod(archive, stageSizePlaceholder) ||
        !appendPod(archive, stageFourCC) || !appendPod(archive, codeMagic) ||
        !appendPod(archive, codeSize) ||
        !appendBytes(archive, spirvWords.data(), static_cast<size_t>(codeSize)) ||
        !appendPod(archive, reflMagic) || !appendPod(archive, reflSize) ||
        !appendBytes(archive, reflBytes.data(), reflBytes.size()))
    {
        error = "Unable to serialize AXSLC stage payload.";
        archive.clear();
        return false;
    }

    const size_t stageSize = archive.size() - stageStart - sizeof(uint32_t) * 2;
    if (!fitsU32(stageSize) || !fitsU32(archive.size()) ||
        !patchU32(archive, sizeof(uint32_t), static_cast<uint32_t>(archive.size())) ||
        !patchU32(archive, stageStart + sizeof(uint32_t), static_cast<uint32_t>(stageSize)))
    {
        error = "AXSLC archive or stage size overflowed.";
        archive.clear();
        return false;
    }

    return true;
}
}  // namespace falkana::shader
