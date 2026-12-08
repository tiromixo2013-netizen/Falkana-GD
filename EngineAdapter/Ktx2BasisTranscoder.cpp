#include "Ktx2BasisTranscoder.h"

#include "basisu_transcoder.h"

#include <algorithm>
#include <limits>
#include <mutex>
#include <utility>

namespace falkana::engine {
namespace {

std::once_flag g_basisInit;

void setError(std::string* out, const char* message) {
    if (out) *out = message;
}

bool dimensionsForLevel(std::uint32_t width, std::uint32_t height,
                        std::uint32_t level, std::uint32_t& outWidth,
                        std::uint32_t& outHeight) {
    if (level >= 32) return false;
    outWidth = std::max(1u, width >> level);
    outHeight = std::max(1u, height >> level);
    return true;
}

bool mapTarget(TextureFormat target, basist::transcoder_texture_format& out,
               std::uint32_t& blockWidth, std::uint32_t& blockHeight) {
    switch (target) {
    case TextureFormat::ASTC_6x6_LDR:
        out = basist::transcoder_texture_format::cTFASTC_LDR_6x6_RGBA;
        blockWidth = 6;
        blockHeight = 6;
        return true;
    case TextureFormat::ETC2_RGBA8:
        out = basist::transcoder_texture_format::cTFETC2_RGBA;
        blockWidth = 4;
        blockHeight = 4;
        return true;
    case TextureFormat::RGBA8:
        out = basist::transcoder_texture_format::cTFRGBA32;
        blockWidth = 1;
        blockHeight = 1;
        return true;
    }
    return false;
}

} // namespace

bool Ktx2BasisTranscoder::transcode(std::span<const std::uint8_t> source,
                                   TextureFormat target,
                                   Ktx2TranscodedImage& output,
                                   std::string* error) {
    output = {};
    if (source.empty() || source.size() > kMaxSourceBytes ||
        source.size() > std::numeric_limits<std::uint32_t>::max()) {
        setError(error, "KTX2 source is empty or exceeds the mobile source-size limit");
        return false;
    }

    std::call_once(g_basisInit, [] { basist::basisu_transcoder_init(); });

    basist::transcoder_texture_format basisFormat{};
    std::uint32_t blockWidth = 0;
    std::uint32_t blockHeight = 0;
    if (!mapTarget(target, basisFormat, blockWidth, blockHeight)) {
        setError(error, "Unsupported Basis output format");
        return false;
    }

    basist::ktx2_transcoder transcoder;
    if (!transcoder.init(source.data(), static_cast<std::uint32_t>(source.size()))) {
        setError(error, "Basis Universal rejected the KTX2 header or level index");
        return false;
    }

    const auto width = transcoder.get_width();
    const auto height = transcoder.get_height();
    const auto levels = transcoder.get_levels();
    const auto layers = std::max(1u, transcoder.get_layers());
    const auto faces = transcoder.get_faces();
    const auto& header = transcoder.get_header();

    if (width == 0 || height == 0 || width > kMaxDimension ||
        height > kMaxDimension || header.m_pixel_depth > 0 ||
        levels == 0 || levels > 32 || (faces != 1 && faces != 6) ||
        layers == 0 || layers > 256) {
        setError(error, "KTX2 dimensions, depth, mip count, layers, or faces are outside the supported mobile profile");
        return false;
    }

    if (!transcoder.start_transcoding()) {
        setError(error, "Basis Universal could not initialize KTX2 transcoding");
        return false;
    }
    if (transcoder.is_video()) {
        setError(error, "KTX2 video textures are not supported by the static asset path");
        return false;
    }

    Ktx2TranscodedImage result;
    result.targetFormat = target;
    result.srgb = transcoder.is_srgb();
    result.width = width;
    result.height = height;
    result.levels = levels;
    result.layers = layers;
    result.faces = faces;

    std::size_t totalOutput = 0;
    result.subresources.reserve(static_cast<std::size_t>(levels) * layers * faces);

    // Basis recommends finishing every layer/face of one mip before moving
    // to the next mip for UASTC+Zstd KTX2 files.
    for (std::uint32_t level = 0; level < levels; ++level) {
        std::uint32_t mipWidth = 0;
        std::uint32_t mipHeight = 0;
        if (!dimensionsForLevel(width, height, level, mipWidth, mipHeight)) {
            setError(error, "Invalid KTX2 mip level");
            return false;
        }

        const std::uint64_t blocksX =
            (static_cast<std::uint64_t>(mipWidth) + blockWidth - 1) / blockWidth;
        const std::uint64_t blocksY =
            (static_cast<std::uint64_t>(mipHeight) + blockHeight - 1) / blockHeight;
        const std::uint64_t blockCount = blocksX * blocksY;
        const std::uint64_t outputUnits =
            target == TextureFormat::RGBA8
                ? static_cast<std::uint64_t>(mipWidth) * mipHeight
                : blockCount;
        if (outputUnits == 0 || outputUnits > std::numeric_limits<std::uint32_t>::max()) {
            setError(error, "KTX2 output block count overflow");
            return false;
        }

        const std::uint32_t byteCount =
            basist::basis_compute_transcoded_image_size_in_bytes(
                basisFormat, mipWidth, mipHeight);
        const std::uint64_t mipOutputBytes =
            static_cast<std::uint64_t>(byteCount) * layers * faces;
        if (byteCount == 0 || mipOutputBytes > kMaxOutputBytes ||
            totalOutput > kMaxOutputBytes - static_cast<std::size_t>(mipOutputBytes)) {
            setError(error, "KTX2 transcoded output exceeds the mobile memory budget");
            return false;
        }

        for (std::uint32_t layer = 0; layer < layers; ++layer) {
            for (std::uint32_t face = 0; face < faces; ++face) {
                Ktx2Subresource subresource;
                subresource.level = level;
                subresource.layer = layer;
                subresource.face = face;
                subresource.width = mipWidth;
                subresource.height = mipHeight;
                subresource.bytes.resize(byteCount);

                if (!transcoder.transcode_image_level(
                        level, layer, face, subresource.bytes.data(),
                        static_cast<std::uint32_t>(outputUnits), basisFormat)) {
                    setError(error, "Basis Universal failed to transcode a KTX2 image level");
                    return false;
                }

                totalOutput += byteCount;
                result.subresources.emplace_back(std::move(subresource));
            }
        }
    }

    output = std::move(result);
    if (error) error->clear();
    return true;
}

} // namespace falkana::engine
