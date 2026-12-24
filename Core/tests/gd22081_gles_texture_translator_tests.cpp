#include "Gd22081GlesTextureTranslator.h"

#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <vector>

using namespace falkana::gd22081;

class TextureCaptureSink final : public VulkanCommandSink {
public:
    bool executeVulkan(const GraphicsCommand& command) override {
        commands.push_back(command);
        return true;
    }
    std::vector<GraphicsCommand> commands;
};

static bool payloadEquals(const std::vector<std::byte>& actual,
                          std::initializer_list<std::uint8_t> expected) {
    if (actual.size() != expected.size()) return false;
    std::size_t i = 0;
    for (const auto value : expected) {
        if (std::to_integer<std::uint8_t>(actual[i++]) != value) return false;
    }
    return true;
}

int main() {
    GraphicsCommandBridge bridge;
    GlObjectNameRegistry names;
    Gd22081GlesTextureTranslator gl(bridge, names);

    std::uint32_t texture = 0;
    gl.genTextures(1, &texture);
    assert(texture != 0);
    assert(names.contains(GlObjectNamespace::Texture, texture));

    gl.bindTexture(Gd22081GlesTextureTranslator::Texture2D, texture);
    assert(gl.boundTexture2D() == texture);
    assert(bridge.pending() == 0); // Binding is consumed by later draw-state translation.

    // Sampler state can be configured before storage allocation and is emitted
    // after CreateTexture so the Vulkan RHI resource already exists.
    gl.texParameteri(Gd22081GlesTextureTranslator::Texture2D,
        Gd22081GlesTextureTranslator::TextureMinFilter,
        Gd22081GlesTextureTranslator::LinearMipmapLinear);
    assert(gl.getError() == Gd22081GlesTextureTranslator::NoError);
    assert(bridge.pending() == 0);

    const std::array<std::uint8_t, 16> rgba{
        255, 0, 0, 255, 0, 255, 0, 255,
        0, 0, 255, 255, 255, 255, 255, 255
    };
    gl.texImage2D(Gd22081GlesTextureTranslator::Texture2D, 0,
        static_cast<std::int32_t>(Gd22081GlesTextureTranslator::RGBA),
        2, 2, 0, Gd22081GlesTextureTranslator::RGBA,
        Gd22081GlesTextureTranslator::UnsignedByte, rgba.data());
    assert(gl.getError() == Gd22081GlesTextureTranslator::NoError);
    assert(bridge.pending() == 3);

    TextureCaptureSink sink;
    assert(bridge.flush(sink));
    assert(sink.commands.size() == 3);
    assert(sink.commands[0].type == GraphicsCommandType::CreateTexture);
    assert(sink.commands[0].object == texture);
    assert(sink.commands[0].args[0] == 2);
    assert(sink.commands[0].args[1] == 2);
    assert(sink.commands[0].args[5] == Gd22081GlesTextureTranslator::FalkanaRgba8);
    assert(sink.commands[1].type == GraphicsCommandType::SetTextureParameter);
    assert(sink.commands[1].args[0] == 1); // MIN_LINEAR
    assert(sink.commands[1].args[2] == 1); // MIP_LINEAR
    assert(sink.commands[2].type == GraphicsCommandType::UploadTexture);
    assert(sink.commands[2].payload.size() == rgba.size());

    const std::array<std::uint8_t, 4> mipPixel{32, 64, 128, 255};
    gl.texImage2D(Gd22081GlesTextureTranslator::Texture2D, 1,
        static_cast<std::int32_t>(Gd22081GlesTextureTranslator::RGBA),
        1, 1, 0, Gd22081GlesTextureTranslator::RGBA,
        Gd22081GlesTextureTranslator::UnsignedByte, mipPixel.data());
    assert(gl.getError() == Gd22081GlesTextureTranslator::NoError);
    assert(bridge.pending() == 1);
    assert(bridge.flush(sink));
    assert(sink.commands.back().type == GraphicsCommandType::UploadTexture);
    assert(sink.commands.back().args[2] == 1);
    assert(sink.commands.back().payload.size() == mipPixel.size());

    gl.texParameteri(Gd22081GlesTextureTranslator::Texture2D,
        Gd22081GlesTextureTranslator::TextureWrapT,
        Gd22081GlesTextureTranslator::ClampToEdge);
    assert(gl.getError() == Gd22081GlesTextureTranslator::NoError);
    assert(bridge.pending() == 1);
    assert(bridge.flush(sink));
    assert(sink.commands.back().type == GraphicsCommandType::SetTextureParameter);
    assert(sink.commands.back().args[4] == 2); // CLAMP_TO_EDGE

    gl.texImage2D(Gd22081GlesTextureTranslator::Texture2D, 0,
        static_cast<std::int32_t>(Gd22081GlesTextureTranslator::RGBA),
        2, 2, 0, Gd22081GlesTextureTranslator::RGBA,
        Gd22081GlesTextureTranslator::UnsignedByte, nullptr);
    assert(gl.getError() == Gd22081GlesTextureTranslator::NoError);
    assert(bridge.pending() == 2); // Null pixel data allocates storage plus sampler state.
    assert(bridge.flush(sink));
    assert(sink.commands[sink.commands.size() - 2].type == GraphicsCommandType::CreateTexture);
    assert(sink.commands.back().type == GraphicsCommandType::SetTextureParameter);
    assert(sink.commands.back().payload.empty());

    gl.texImage2D(Gd22081GlesTextureTranslator::Texture2D, 0,
        static_cast<std::int32_t>(Gd22081GlesTextureTranslator::RGBA),
        2, 2, 0, Gd22081GlesTextureTranslator::RGBA, 0x1401u, rgba.data());
    assert(gl.getError() == Gd22081GlesTextureTranslator::InvalidEnum);


    // GLES2 unpack alignment and RGB row padding are converted to tightly
    // packed RGBA8 before the Vulkan upload command is queued.
    gl.pixelStorei(Gd22081GlesTextureTranslator::UnpackAlignment, 4);
    assert(gl.getError() == Gd22081GlesTextureTranslator::NoError);
    const std::array<std::uint8_t, 8> paddedRgb{10, 20, 30, 0xEE, 40, 50, 60, 0xDD};
    gl.texImage2D(Gd22081GlesTextureTranslator::Texture2D, 0,
        static_cast<std::int32_t>(Gd22081GlesTextureTranslator::RGB),
        1, 2, 0, Gd22081GlesTextureTranslator::RGB,
        Gd22081GlesTextureTranslator::UnsignedByte, paddedRgb.data());
    assert(gl.getError() == Gd22081GlesTextureTranslator::NoError);
    assert(bridge.flush(sink));
    const auto& paddedUpload = sink.commands.back();
    assert(paddedUpload.type == GraphicsCommandType::UploadTexture);
    assert(payloadEquals(paddedUpload.payload, {10,20,30,255,40,50,60,255}));

    gl.pixelStorei(Gd22081GlesTextureTranslator::UnpackAlignment, 1);
    assert(gl.getError() == Gd22081GlesTextureTranslator::NoError);
    const std::array<std::uint8_t, 6> tightlyPackedRgb{1, 2, 3, 4, 5, 6};
    gl.texImage2D(Gd22081GlesTextureTranslator::Texture2D, 0,
        static_cast<std::int32_t>(Gd22081GlesTextureTranslator::RGB),
        1, 2, 0, Gd22081GlesTextureTranslator::RGB,
        Gd22081GlesTextureTranslator::UnsignedByte, tightlyPackedRgb.data());
    assert(gl.getError() == Gd22081GlesTextureTranslator::NoError);
    assert(bridge.flush(sink));
    assert(payloadEquals(sink.commands.back().payload, {1,2,3,255,4,5,6,255}));
    gl.pixelStorei(Gd22081GlesTextureTranslator::UnpackAlignment, 3);
    assert(gl.getError() == Gd22081GlesTextureTranslator::InvalidValue);
    gl.pixelStorei(0x0CF4u, 4);
    assert(gl.getError() == Gd22081GlesTextureTranslator::InvalidEnum);


    // Generate the complete RGBA8 mip chain from the retained base level.
    const std::array<std::uint8_t, 16> mipBase{
        0,0,0,255, 100,100,100,255,
        200,200,200,255, 255,255,255,255
    };
    gl.texImage2D(Gd22081GlesTextureTranslator::Texture2D, 0,
        static_cast<std::int32_t>(Gd22081GlesTextureTranslator::RGBA),
        2, 2, 0, Gd22081GlesTextureTranslator::RGBA,
        Gd22081GlesTextureTranslator::UnsignedByte, mipBase.data());
    assert(gl.getError() == Gd22081GlesTextureTranslator::NoError);
    assert(bridge.flush(sink));
    gl.generateMipmap(Gd22081GlesTextureTranslator::Texture2D);
    assert(gl.getError() == Gd22081GlesTextureTranslator::NoError);
    assert(bridge.pending() == 1);
    assert(bridge.flush(sink));
    assert(sink.commands.back().type == GraphicsCommandType::UploadTexture);
    assert(sink.commands.back().args[2] == 1);
    assert(payloadEquals(sink.commands.back().payload, {139,139,139,255}));

    const std::array<std::uint32_t, 2> duplicateDeletes{texture, texture};
    gl.deleteTextures(2, duplicateDeletes.data());
    assert(!names.contains(GlObjectNamespace::Texture, texture));
    assert(bridge.pending() == 1);
    assert(bridge.flush(sink));
    assert(sink.commands.back().type == GraphicsCommandType::DeleteTexture);

    gl.texImage2D(Gd22081GlesTextureTranslator::Texture2D, 0,
        static_cast<std::int32_t>(Gd22081GlesTextureTranslator::RGBA),
        2, 2, 0, Gd22081GlesTextureTranslator::RGBA,
        Gd22081GlesTextureTranslator::UnsignedByte, rgba.data());
    assert(gl.getError() == Gd22081GlesTextureTranslator::InvalidOperation);
    return 0;
}
