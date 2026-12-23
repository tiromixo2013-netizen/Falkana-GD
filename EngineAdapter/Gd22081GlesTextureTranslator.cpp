#include "Gd22081GlesTextureTranslator.h"

#include <algorithm>
#include <cstring>
#include <limits>
#include <new>
#include <vector>
#include <unordered_set>

namespace falkana::gd22081 {

void Gd22081GlesTextureTranslator::setError(std::uint32_t error) noexcept {
    if (error_ == NoError)
        error_ = error;
}

void Gd22081GlesTextureTranslator::genTextures(std::int32_t count, Name* output) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (count < 0 || (count > 0 && !output)) {
        setError(InvalidValue);
        return;
    }
    if (count == 0)
        return;
    std::vector<Name> generated;
    if (!names_.generate(GlObjectNamespace::Texture,
                         static_cast<std::size_t>(count), generated)) {
        setError(OutOfMemory);
        return;
    }
    for (std::size_t i = 0; i < generated.size(); ++i)
        output[i] = generated[i];
}

void Gd22081GlesTextureTranslator::deleteTextures(
    std::int32_t count, const Name* textures) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (count < 0 || (count > 0 && !textures)) {
        setError(InvalidValue);
        return;
    }
    std::vector<GraphicsCommand> batch;
    std::unordered_set<Name> unique;
    try {
        batch.reserve(static_cast<std::size_t>(count));
        unique.reserve(static_cast<std::size_t>(count));
        for (std::int32_t i = 0; i < count; ++i) {
            const Name name = textures[i];
            if (name == 0 || !unique.insert(name).second)
                continue;
            const auto state = textures_.find(name);
            if (state != textures_.end() && state->second.allocated) {
                GraphicsCommand command{};
                command.type = GraphicsCommandType::DeleteTexture;
                command.object = name;
                batch.emplace_back(std::move(command));
            }
        }
    } catch (const std::bad_alloc&) {
        setError(OutOfMemory);
        return;
    }
    // Do not partially delete names if queue allocation fails.
    if (!bridge_.submitBatch(std::move(batch))) {
        setError(OutOfMemory);
        return;
    }
    for (Name name : unique) {
        textures_.erase(name);
        names_.erase(GlObjectNamespace::Texture, name);
        for (auto& binding : texture2DBindings_)
            if (binding == name)
                binding = 0;
    }
}

void Gd22081GlesTextureTranslator::activeTexture(std::uint32_t texture) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (texture < Texture0 || texture - Texture0 >= maxTextureUnits_) {
        setError(InvalidEnum);
        return;
    }
    activeTextureUnit_ = texture - Texture0;
}

void Gd22081GlesTextureTranslator::bindTexture(std::uint32_t target, Name texture) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (target != Texture2D) {
        setError(InvalidEnum);
        return;
    }
    if (texture != 0 && !names_.contains(GlObjectNamespace::Texture, texture)) {
        setError(InvalidOperation);
        return;
    }
    if (texture != 0) {
        try {
            textures_.try_emplace(texture);
        } catch (const std::bad_alloc&) {
            setError(OutOfMemory);
            return;
        }
    }
    texture2DBindings_[activeTextureUnit_] = texture;

}


void Gd22081GlesTextureTranslator::texParameteri(
    std::uint32_t target, std::uint32_t pname, std::int32_t param) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (target != Texture2D) { setError(InvalidEnum); return; }
    if (texture2DBindings_[activeTextureUnit_] == 0) { setError(InvalidOperation); return; }
    auto found = textures_.find(texture2DBindings_[activeTextureUnit_]);
    if (found == textures_.end()) { setError(InvalidOperation); return; }
    auto next = found->second;
    switch (pname) {
    case TextureMinFilter:
        switch (param) {
        case Nearest: next.minFilter = 0; next.mipFilter = 3; break;
        case Linear: next.minFilter = 1; next.mipFilter = 3; break;
        case NearestMipmapNearest: next.minFilter = 0; next.mipFilter = 0; break;
        case LinearMipmapNearest: next.minFilter = 1; next.mipFilter = 0; break;
        case NearestMipmapLinear: next.minFilter = 0; next.mipFilter = 1; break;
        case LinearMipmapLinear: next.minFilter = 1; next.mipFilter = 1; break;
        default: setError(InvalidEnum); return;
        }
        break;
    case TextureMagFilter:
        if (param == Nearest) next.magFilter = 0;
        else if (param == Linear) next.magFilter = 1;
        else { setError(InvalidEnum); return; }
        break;
    case TextureWrapS:
    case TextureWrapT: {
        std::uint64_t mode = 0;
        if (param == Repeat) mode = 0;
        else if (param == MirroredRepeat) mode = 1;
        else if (param == ClampToEdge) mode = 2;
        else { setError(InvalidEnum); return; }
        if (pname == TextureWrapS) next.wrapS = mode;
        else next.wrapT = mode;
        break;
    }
    default: setError(InvalidEnum); return;
    }
    if (found->second.allocated) {
        GraphicsCommand command{};
        command.type = GraphicsCommandType::SetTextureParameter;
        command.object = texture2DBindings_[activeTextureUnit_];
        command.args[0] = next.minFilter;
        command.args[1] = next.magFilter;
        command.args[2] = next.mipFilter;
        command.args[3] = next.wrapS;
        command.args[4] = next.wrapT;
        if (!bridge_.submit(std::move(command))) { setError(OutOfMemory); return; }
    }
    found->second = next;
}

void Gd22081GlesTextureTranslator::pixelStorei(
    std::uint32_t pname, std::int32_t param) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (pname != UnpackAlignment) {
        setError(InvalidEnum);
        return;
    }
    if (param != 1 && param != 2 && param != 4 && param != 8) {
        setError(InvalidValue);
        return;
    }
    unpackAlignment_ = static_cast<std::uint32_t>(param);
}

std::int32_t Gd22081GlesTextureTranslator::unpackAlignment() const noexcept {
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<std::int32_t>(unpackAlignment_);
}

void Gd22081GlesTextureTranslator::compressedTexImage2D(
    std::uint32_t target, std::int32_t level, std::uint32_t internalFormat,
    std::int32_t width, std::int32_t height, std::int32_t border,
    std::int32_t imageSize, const void* data) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (target != Texture2D) { setError(InvalidEnum); return; }
    std::uint64_t pixelFormat = 0;
    std::size_t blockBytes = 0;
    std::size_t blockWidth = 4;
    std::size_t blockHeight = 4;
    if (internalFormat == 0x8D64u || internalFormat == 0x9274u) {
        pixelFormat = internalFormat == 0x8D64u ? FalkanaEtc1 : FalkanaEtc2Rgb;
        blockBytes = 8;
    } else if (internalFormat == 0x9278u) {
        pixelFormat = FalkanaEtc2Rgba;
        blockBytes = 16;
    } else if (internalFormat == 0x93B4u) { // GL_COMPRESSED_RGBA_ASTC_6x6_KHR
        pixelFormat = FalkanaAstc6x6;
        blockBytes = 16;
        blockWidth = 6;
        blockHeight = 6;
    } else {
        setError(InvalidEnum);
        return;
    }
    if (level < 0 || width <= 0 || height <= 0 || border != 0 || imageSize <= 0 ||
        !data || width > std::numeric_limits<std::uint16_t>::max() ||
        height > std::numeric_limits<std::uint16_t>::max()) {
        setError(InvalidValue);
        return;
    }
    const auto name = texture2DBindings_[activeTextureUnit_];
    if (!name) { setError(InvalidOperation); return; }
    const auto w = static_cast<std::size_t>(width);
    const auto h = static_cast<std::size_t>(height);
    const auto blocksX = (w + blockWidth - 1u) / blockWidth;
    const auto blocksY = (h + blockHeight - 1u) / blockHeight;
    if (blocksX > std::numeric_limits<std::size_t>::max() / blocksY ||
        blocksX * blocksY > std::numeric_limits<std::size_t>::max() / blockBytes) {
        setError(InvalidValue);
        return;
    }
    const auto expectedBytes = blocksX * blocksY * blockBytes;
    if (expectedBytes != static_cast<std::size_t>(imageSize) || expectedBytes > MaxTextureBytes) {
        setError(InvalidValue);
        return;
    }
    auto stateIt = textures_.find(name);
    if (stateIt == textures_.end()) { setError(InvalidOperation); return; }
    auto& state = stateIt->second;
    const bool allocateBase = level == 0;
    std::uint32_t fullMipLevels = 1;
    if (allocateBase) {
        auto mipWidth = static_cast<std::uint32_t>(w);
        auto mipHeight = static_cast<std::uint32_t>(h);
        while (mipWidth > 1 || mipHeight > 1) {
            mipWidth = std::max(1u, mipWidth / 2u);
            mipHeight = std::max(1u, mipHeight / 2u);
            ++fullMipLevels;
        }
    } else {
        if (!state.allocated || !state.compressed || state.pixelFormat != pixelFormat) {
            setError(InvalidOperation);
            return;
        }
        if (static_cast<std::uint32_t>(level) >= state.allocatedMipLevels ||
            w != std::max(1u, state.width >> level) ||
            h != std::max(1u, state.height >> level)) {
            setError(InvalidValue);
            return;
        }
    }
    std::vector<GraphicsCommand> batch;
    try {
        batch.reserve(allocateBase ? 3u : 1u);
        if (allocateBase) {
            GraphicsCommand create{};
            create.type = GraphicsCommandType::CreateTexture;
            create.object = name;
            create.target = Texture2D;
            create.args[0] = w;
            create.args[1] = h;
            create.args[2] = 1;
            create.args[3] = fullMipLevels;
            create.args[4] = 1;
            create.args[5] = pixelFormat;
            create.args[6] = 0; // Sampled-only compressed texture; not a render target.
            create.args[7] = FalkanaTexture2D;
            batch.emplace_back(std::move(create));
            GraphicsCommand sampler{};
            sampler.type = GraphicsCommandType::SetTextureParameter;
            sampler.object = name;
            sampler.args[0] = state.minFilter;
            sampler.args[1] = state.magFilter;
            sampler.args[2] = state.mipFilter;
            sampler.args[3] = state.wrapS;
            sampler.args[4] = state.wrapT;
            batch.emplace_back(std::move(sampler));
        }
        GraphicsCommand upload{};
        upload.type = GraphicsCommandType::UploadTexture;
        upload.object = name;
        upload.args[0] = w;
        upload.args[1] = h;
        upload.args[2] = static_cast<std::uint64_t>(level);
        upload.args[3] = 0;
        upload.args[4] = 1;
        upload.payload.resize(expectedBytes);
        std::memcpy(upload.payload.data(), data, expectedBytes);
        batch.emplace_back(std::move(upload));
    } catch (const std::bad_alloc&) {
        setError(OutOfMemory);
        return;
    }
    if (!bridge_.submitBatch(std::move(batch))) { setError(OutOfMemory); return; }
    if (allocateBase) {
        state.width = static_cast<std::uint32_t>(w);
        state.height = static_cast<std::uint32_t>(h);
        state.allocatedMipLevels = fullMipLevels;
        state.levels = 1;
        state.allocated = true;
        state.compressed = true;
        state.pixelFormat = pixelFormat;
        state.mipPixels.clear();
    } else {
        state.levels = std::max(state.levels, static_cast<std::uint32_t>(level) + 1u);
    }
}

void Gd22081GlesTextureTranslator::texImage2D(
    std::uint32_t target, std::int32_t level, std::int32_t internalFormat,
    std::int32_t width, std::int32_t height, std::int32_t border,
    std::uint32_t format, std::uint32_t type, const void* pixels) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (target != Texture2D || type != UnsignedByte) {
        setError(InvalidEnum);
        return;
    }
    if (format != Alpha && format != Luminance && format != LuminanceAlpha &&
        format != RGB && format != RGBA) {
        setError(InvalidEnum);
        return;
    }
    if (internalFormat != static_cast<std::int32_t>(format)) {
        setError(InvalidValue);
        return;
    }
    if (level < 0 || width <= 0 || height <= 0 || border != 0 ||
        width > std::numeric_limits<std::uint16_t>::max() ||
        height > std::numeric_limits<std::uint16_t>::max()) {
        setError(InvalidValue);
        return;
    }
    if (texture2DBindings_[activeTextureUnit_] == 0) {
        setError(InvalidOperation);
        return;
    }
    const auto w = static_cast<std::size_t>(width);
    const auto h = static_cast<std::size_t>(height);
    if (w > MaxTextureBytes / 4u / h) {
        setError(InvalidValue);
        return;
    }
    const std::size_t components = format == Alpha || format == Luminance ? 1u
        : format == LuminanceAlpha ? 2u : format == RGB ? 3u : 4u;
    if (w > std::numeric_limits<std::size_t>::max() / components) {
        setError(InvalidValue);
        return;
    }
    const std::size_t sourceRowBytes = w * components;
    const std::size_t alignment = unpackAlignment_;
    if (sourceRowBytes > std::numeric_limits<std::size_t>::max() - (alignment - 1u)) {
        setError(InvalidValue);
        return;
    }
    const std::size_t sourceStride =
        ((sourceRowBytes + alignment - 1u) / alignment) * alignment;
    if (h > 1u && sourceStride > std::numeric_limits<std::size_t>::max() / (h - 1u)) {
        setError(InvalidValue);
        return;
    }
    const std::size_t sourceBytes = h == 0 ? 0 : sourceStride * (h - 1u) + sourceRowBytes;
    const std::size_t byteCount = w * h * 4u;

    auto stateIt = textures_.find(texture2DBindings_[activeTextureUnit_]);
    if (stateIt == textures_.end()) {
        try {
            stateIt = textures_.try_emplace(texture2DBindings_[activeTextureUnit_]).first;
        } catch (const std::bad_alloc&) {
            setError(OutOfMemory);
            return;
        }
    }
    auto& state = stateIt->second;
    const bool allocateBase = level == 0;
    std::uint32_t fullMipLevels = 1;
    if (allocateBase) {
        auto mipWidth = static_cast<std::uint32_t>(w);
        auto mipHeight = static_cast<std::uint32_t>(h);
        while (mipWidth > 1 || mipHeight > 1) {
            mipWidth = std::max(1u, mipWidth / 2u);
            mipHeight = std::max(1u, mipHeight / 2u);
            ++fullMipLevels;
        }
    } else {
        if (!state.allocated || state.compressed) {
            setError(InvalidOperation);
            return;
        }
        if (static_cast<std::uint32_t>(level) >= state.allocatedMipLevels) {
            setError(InvalidValue);
            return;
        }
        const auto expectedWidth = std::max(1u, state.width >> level);
        const auto expectedHeight = std::max(1u, state.height >> level);
        if (w != expectedWidth || h != expectedHeight) {
            setError(InvalidValue);
            return;
        }
    }

    std::vector<std::uint8_t> rgbaPixels;
    if (pixels) {
        try {
            rgbaPixels.resize(byteCount);
        } catch (const std::bad_alloc&) {
            setError(OutOfMemory);
            return;
        }
        const auto* source = static_cast<const std::uint8_t*>(pixels);
        for (std::size_t row = 0; row < h; ++row) {
            const auto* src = source + row * sourceStride;
            auto* dst = rgbaPixels.data() + row * w * 4u;
            for (std::size_t col = 0; col < w; ++col) {
                const auto* p = src + col * components;
                auto* q = dst + col * 4u;
                switch (format) {
                case Alpha: q[0] = q[1] = q[2] = 0; q[3] = p[0]; break;
                case Luminance: q[0] = q[1] = q[2] = p[0]; q[3] = 255; break;
                case LuminanceAlpha: q[0] = q[1] = q[2] = p[0]; q[3] = p[1]; break;
                case RGB: q[0] = p[0]; q[1] = p[1]; q[2] = p[2]; q[3] = 255; break;
                case RGBA: q[0] = p[0]; q[1] = p[1]; q[2] = p[2]; q[3] = p[3]; break;
                default: break;
                }
            }
        }
    }
    (void)sourceBytes;
    std::vector<std::vector<std::uint8_t>> nextMipPixels;
    try {
        nextMipPixels = allocateBase
            ? std::vector<std::vector<std::uint8_t>>(fullMipLevels)
            : stateIt->second.mipPixels;
        if (static_cast<std::size_t>(level) >= nextMipPixels.size())
            nextMipPixels.resize(static_cast<std::size_t>(level) + 1u);
        if (pixels)
            nextMipPixels[static_cast<std::size_t>(level)] = rgbaPixels;
        else
            nextMipPixels[static_cast<std::size_t>(level)].clear();
    } catch (const std::bad_alloc&) {
        setError(OutOfMemory);
        return;
    }

    std::vector<GraphicsCommand> batch;
    try {
        batch.reserve(allocateBase ? (pixels ? 3u : 2u) : (pixels ? 1u : 0u));
        if (allocateBase) {
            GraphicsCommand create{};
            create.type = GraphicsCommandType::CreateTexture;
            create.object = texture2DBindings_[activeTextureUnit_];
            create.target = Texture2D;
            create.args[0] = w;
            create.args[1] = h;
            create.args[2] = 1;
            create.args[3] = fullMipLevels;
            create.args[4] = 1;
            create.args[5] = FalkanaRgba8;
            create.args[6] = FalkanaReadOnly;
            create.args[7] = FalkanaTexture2D;
            batch.emplace_back(std::move(create));

            GraphicsCommand sampler{};
            sampler.type = GraphicsCommandType::SetTextureParameter;
            sampler.object = texture2DBindings_[activeTextureUnit_];
            sampler.args[0] = state.minFilter;
            sampler.args[1] = state.magFilter;
            sampler.args[2] = state.mipFilter;
            sampler.args[3] = state.wrapS;
            sampler.args[4] = state.wrapT;
            batch.emplace_back(std::move(sampler));
        }
        if (pixels) {
            GraphicsCommand upload{};
            upload.type = GraphicsCommandType::UploadTexture;
            upload.object = texture2DBindings_[activeTextureUnit_];
            upload.args[0] = w;
            upload.args[1] = h;
            upload.args[2] = static_cast<std::uint64_t>(level);
            upload.args[3] = 0;
            upload.args[4] = 0;
            upload.payload.resize(byteCount);
            std::memcpy(upload.payload.data(), rgbaPixels.data(), byteCount);
            batch.emplace_back(std::move(upload));
        }
    } catch (const std::bad_alloc&) {
        setError(OutOfMemory);
        return;
    }

    if (!bridge_.submitBatch(std::move(batch))) {
        setError(OutOfMemory);
        return;
    }
    state.mipPixels = std::move(nextMipPixels);
    if (allocateBase) {
        state.width = static_cast<std::uint32_t>(w);
        state.height = static_cast<std::uint32_t>(h);
        state.allocatedMipLevels = fullMipLevels;
        state.levels = 1;
        state.allocated = true;
        state.compressed = false;
        state.pixelFormat = FalkanaRgba8;
    } else {
        state.levels = std::max(state.levels, static_cast<std::uint32_t>(level) + 1u);
    }
}


void Gd22081GlesTextureTranslator::generateMipmap(std::uint32_t target) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (target != Texture2D) { setError(InvalidEnum); return; }
    const Name name = texture2DBindings_[activeTextureUnit_];
    if (name == 0) { setError(InvalidOperation); return; }
    auto found = textures_.find(name);
    if (found == textures_.end() || !found->second.allocated || found->second.compressed ||
        found->second.mipPixels.empty() || found->second.mipPixels[0].empty()) {
        setError(InvalidOperation);
        return;
    }
    auto& state = found->second;
    if (state.allocatedMipLevels <= 1u) return;
    std::vector<std::vector<std::uint8_t>> generated;
    std::vector<GraphicsCommand> batch;
    try {
        generated = state.mipPixels;
        generated.resize(state.allocatedMipLevels);
        batch.reserve(state.allocatedMipLevels - 1u);
        std::uint32_t srcWidth = state.width;
        std::uint32_t srcHeight = state.height;
        for (std::uint32_t level = 1; level < state.allocatedMipLevels; ++level) {
            const std::uint32_t dstWidth = std::max(1u, srcWidth / 2u);
            const std::uint32_t dstHeight = std::max(1u, srcHeight / 2u);
            const auto& src = generated[level - 1u];
            if (src.empty()) { setError(InvalidOperation); return; }
            std::vector<std::uint8_t> dst(static_cast<std::size_t>(dstWidth) * dstHeight * 4u);
            for (std::uint32_t y = 0; y < dstHeight; ++y) {
                for (std::uint32_t x = 0; x < dstWidth; ++x) {
                    const std::uint32_t x0 = x * 2u, y0 = y * 2u;
                    const std::uint32_t x1 = std::min(x0 + 1u, srcWidth - 1u);
                    const std::uint32_t y1 = std::min(y0 + 1u, srcHeight - 1u);
                    const std::size_t offsets[4] = {
                        (static_cast<std::size_t>(y0) * srcWidth + x0) * 4u,
                        (static_cast<std::size_t>(y0) * srcWidth + x1) * 4u,
                        (static_cast<std::size_t>(y1) * srcWidth + x0) * 4u,
                        (static_cast<std::size_t>(y1) * srcWidth + x1) * 4u
                    };
                    auto* pixel = dst.data() + (static_cast<std::size_t>(y) * dstWidth + x) * 4u;
                    for (std::size_t channel = 0; channel < 4u; ++channel) {
                        const unsigned sum = src[offsets[0] + channel] + src[offsets[1] + channel] +
                            src[offsets[2] + channel] + src[offsets[3] + channel];
                        pixel[channel] = static_cast<std::uint8_t>((sum + 2u) / 4u);
                    }
                }
            }
            GraphicsCommand upload{};
            upload.type = GraphicsCommandType::UploadTexture;
            upload.object = name;
            upload.args[0] = dstWidth;
            upload.args[1] = dstHeight;
            upload.args[2] = level;
            upload.args[3] = 0;
            upload.args[4] = 0;
            upload.payload.resize(dst.size());
            std::memcpy(upload.payload.data(), dst.data(), dst.size());
            batch.emplace_back(std::move(upload));
            generated[level] = std::move(dst);
            srcWidth = dstWidth;
            srcHeight = dstHeight;
        }
    } catch (const std::bad_alloc&) {
        setError(OutOfMemory);
        return;
    }
    if (!bridge_.submitBatch(std::move(batch))) {
        setError(OutOfMemory);
        return;
    }
    state.mipPixels = std::move(generated);
    state.levels = state.allocatedMipLevels;
}

std::uint32_t Gd22081GlesTextureTranslator::getError() noexcept {
    std::lock_guard<std::mutex> lock(mutex_);
    const auto result = error_;
    error_ = NoError;
    return result;
}

bool Gd22081GlesTextureTranslator::textureStorage(
    Name name, std::uint32_t& width, std::uint32_t& height) const noexcept {
    std::lock_guard<std::mutex> lock(mutex_);
    const auto it = textures_.find(name);
    if (name == 0 || it == textures_.end() || !it->second.allocated ||
        it->second.width == 0 || it->second.height == 0)
        return false;
    width = it->second.width;
    height = it->second.height;
    return true;
}

bool Gd22081GlesTextureTranslator::textureColorRenderable(Name name) const noexcept {
    std::lock_guard<std::mutex> lock(mutex_);
    const auto it = textures_.find(name);
    return name != 0 && it != textures_.end() && it->second.allocated &&
           !it->second.compressed && it->second.pixelFormat == FalkanaRgba8;
}

std::uint32_t Gd22081GlesTextureTranslator::activeTextureUnit() const noexcept {
    std::lock_guard<std::mutex> lock(mutex_);
    return activeTextureUnit_;
}

Gd22081GlesTextureTranslator::Name
Gd22081GlesTextureTranslator::boundTexture2D(std::uint32_t unit) const noexcept {
    std::lock_guard<std::mutex> lock(mutex_);
    return unit < maxTextureUnits_ ? texture2DBindings_[unit] : 0;
}

Gd22081GlesTextureTranslator::Name
Gd22081GlesTextureTranslator::boundTexture2D() const noexcept {
    std::lock_guard<std::mutex> lock(mutex_);
    return texture2DBindings_[activeTextureUnit_];
}

} // namespace falkana::gd22081
