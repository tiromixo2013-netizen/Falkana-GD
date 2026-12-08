#include "Gd22081GlesTextureTranslator.h"

#include <cstring>
#include <limits>
#include <new>
#include <vector>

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
    for (std::int32_t i = 0; i < count; ++i) {
        const Name name = textures[i];
        if (name == 0)
            continue;
        const auto state = textures_.find(name);
        if (state != textures_.end() && state->second.allocated) {
            GraphicsCommand command{};
            command.type = GraphicsCommandType::DeleteTexture;
            command.object = name;
            if (!bridge_.submit(std::move(command))) {
                setError(OutOfMemory);
                return;
            }
        }
        textures_.erase(name);
        names_.erase(GlObjectNamespace::Texture, name);
        if (texture2D_ == name)
            texture2D_ = 0;
    }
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
    if (texture != 0)
        textures_.try_emplace(texture);
    texture2D_ = texture;

    GraphicsCommand command{};
    command.type = GraphicsCommandType::BindTexture;
    command.target = target;
    command.object = texture;
    if (!bridge_.submit(std::move(command)))
        setError(OutOfMemory);
}

void Gd22081GlesTextureTranslator::texImage2D(
    std::uint32_t target, std::int32_t level, std::int32_t internalFormat,
    std::int32_t width, std::int32_t height, std::int32_t border,
    std::uint32_t format, std::uint32_t type, const void* pixels) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (target != Texture2D || format != RGBA || type != UnsignedByte ||
        internalFormat != static_cast<std::int32_t>(RGBA)) {
        setError(InvalidEnum);
        return;
    }
    if (level < 0 || width <= 0 || height <= 0 || border != 0 ||
        width > std::numeric_limits<std::uint16_t>::max() ||
        height > std::numeric_limits<std::uint16_t>::max()) {
        setError(InvalidValue);
        return;
    }
    if (texture2D_ == 0) {
        setError(InvalidOperation);
        return;
    }
    const auto w = static_cast<std::size_t>(width);
    const auto h = static_cast<std::size_t>(height);
    if (w > MaxTextureBytes / 4u / h) {
        setError(InvalidValue);
        return;
    }
    const std::size_t byteCount = w * h * 4u;
    auto& state = textures_[texture2D_];
    if (level != 0 && (!state.allocated || state.width != w || state.height != h)) {
        setError(InvalidOperation);
        return;
    }

    GraphicsCommand create{};
    create.type = GraphicsCommandType::CreateTexture;
    create.object = texture2D_;
    create.target = Texture2D;
    create.args[0] = w;
    create.args[1] = h;
    create.args[2] = 1;
    create.args[3] = static_cast<std::uint64_t>(level) + 1u;
    create.args[4] = 1;
    create.args[5] = FalkanaRgba8;
    create.args[6] = FalkanaReadOnly;
    create.args[7] = FalkanaTexture2D;
    if (!bridge_.submit(std::move(create))) {
        setError(OutOfMemory);
        return;
    }

    if (pixels) {
        GraphicsCommand upload{};
        upload.type = GraphicsCommandType::UploadTexture;
        upload.object = texture2D_;
        upload.args[0] = w;
        upload.args[1] = h;
        upload.args[2] = static_cast<std::uint64_t>(level);
        upload.args[3] = 0;
        upload.args[4] = 0;
        try {
            upload.payload.resize(byteCount);
        } catch (const std::bad_alloc&) {
            setError(OutOfMemory);
            return;
        }
        std::memcpy(upload.payload.data(), pixels, byteCount);
        if (!bridge_.submit(std::move(upload))) {
            setError(OutOfMemory);
            return;
        }
    }
    state.width = static_cast<std::uint32_t>(w);
    state.height = static_cast<std::uint32_t>(h);
    state.levels = static_cast<std::uint32_t>(level) + 1u;
    state.allocated = true;
}

std::uint32_t Gd22081GlesTextureTranslator::getError() noexcept {
    std::lock_guard<std::mutex> lock(mutex_);
    const auto result = error_;
    error_ = NoError;
    return result;
}

Gd22081GlesTextureTranslator::Name
Gd22081GlesTextureTranslator::boundTexture2D() const noexcept {
    std::lock_guard<std::mutex> lock(mutex_);
    return texture2D_;
}

} // namespace falkana::gd22081
