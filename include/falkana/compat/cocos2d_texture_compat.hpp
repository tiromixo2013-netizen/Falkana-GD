#pragma once

// Source-level adapters for the texture operations observed in the selected
// Geometry Dash 2.2081 decompilation. Legacy GL sampler values are translated
// explicitly into Axmol RHI sampler descriptors.

#include "falkana/compat/cocos2d_types.hpp"

#include <cstdint>
#include <string_view>

namespace cocos2d::compat {

struct CCTexParams {
    std::uint32_t minFilter;
    std::uint32_t magFilter;
    std::uint32_t wrapS;
    std::uint32_t wrapT;
};

inline constexpr std::uint32_t kGLNearest = 0x2600;
inline constexpr std::uint32_t kGLLinear = 0x2601;
inline constexpr std::uint32_t kGLNearestMipmapNearest = 0x2700;
inline constexpr std::uint32_t kGLLinearMipmapNearest = 0x2701;
inline constexpr std::uint32_t kGLNearestMipmapLinear = 0x2702;
inline constexpr std::uint32_t kGLLinearMipmapLinear = 0x2703;
inline constexpr std::uint32_t kGLRepeat = 0x2901;
inline constexpr std::uint32_t kGLMirroredRepeat = 0x8370;
inline constexpr std::uint32_t kGLClampToEdge = 0x812F;

inline ax::rhi::SamplerFilter minFilter(std::uint32_t value) noexcept {
    switch (value) {
        case kGLNearest:
        case kGLNearestMipmapNearest:
        case kGLNearestMipmapLinear:
            return ax::rhi::SamplerFilter::MIN_NEAREST;
        default:
            return ax::rhi::SamplerFilter::MIN_LINEAR;
    }
}

inline ax::rhi::SamplerFilter mipFilter(std::uint32_t value) noexcept {
    switch (value) {
        case kGLNearestMipmapNearest:
        case kGLLinearMipmapNearest:
            return ax::rhi::SamplerFilter::MIP_NEAREST;
        case kGLNearestMipmapLinear:
        case kGLLinearMipmapLinear:
            return ax::rhi::SamplerFilter::MIP_LINEAR;
        default:
            return ax::rhi::SamplerFilter::MIP_DEFAULT;
    }
}

inline ax::rhi::SamplerFilter magFilter(std::uint32_t value) noexcept {
    return value == kGLNearest ? ax::rhi::SamplerFilter::MAG_NEAREST
                               : ax::rhi::SamplerFilter::MAG_LINEAR;
}

inline ax::rhi::SamplerAddressMode addressMode(std::uint32_t value) noexcept {
    switch (value) {
        case kGLRepeat: return ax::rhi::SamplerAddressMode::REPEAT;
        case kGLMirroredRepeat: return ax::rhi::SamplerAddressMode::MIRROR;
        case kGLClampToEdge: return ax::rhi::SamplerAddressMode::CLAMP;
        default: return ax::rhi::SamplerAddressMode::CLAMP;
    }
}

inline ax::rhi::SamplerDesc samplerDesc(const CCTexParams& params) noexcept {
    ax::rhi::SamplerDesc result{};
    result.minFilter = minFilter(params.minFilter);
    result.magFilter = magFilter(params.magFilter);
    result.mipFilter = mipFilter(params.minFilter);
    result.sAddressMode = addressMode(params.wrapS);
    result.tAddressMode = addressMode(params.wrapT);
    return result;
}

inline void setTexParameters(CCTexture2D& texture, const CCTexParams& params) {
    texture.setTexParameters(samplerDesc(params));
}

inline CCTextureCache* sharedTextureCache() noexcept {
    auto* director = CCDirector::getInstance();
    return director ? director->getTextureCache() : nullptr;
}

inline CCTexture2D* addImage(CCTextureCache& cache, std::string_view path,
                             bool generateMipmaps = false) {
    return cache.addImage(path, generateMipmaps);
}

inline CCTexture2D* getTextureForKey(const CCTextureCache& cache,
                                     std::string_view key) {
    return cache.getTextureForKey(key);
}

inline CCSprite* createSprite(std::string_view filename) {
    return CCSprite::create(filename);
}

inline CCSprite* createSprite(CCTexture2D* texture) {
    return texture ? CCSprite::createWithTexture(texture) : nullptr;
}

} // namespace cocos2d::compat
