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

    // Active texture selection and per-unit bindings are independent.
    GraphicsCommandBridge unitBridge;
    GlObjectNameRegistry unitNames;
    Gd22081GlesTextureTranslator units(unitBridge, unitNames);
    std::array<std::uint32_t, 2> unitTextures{};
    units.genTextures(2, unitTextures.data());
    units.bindTexture(Gd22081GlesTextureTranslator::Texture2D, unitTextures[0]);
    assert(units.boundTexture2D() == unitTextures[0]);
    units.activeTexture(Gd22081GlesTextureTranslator::Texture0 + 1);
    units.bindTexture(Gd22081GlesTextureTranslator::Texture2D, unitTextures[1]);
    assert(units.boundTexture2D() == unitTextures[1]);
    units.activeTexture(Gd22081GlesTextureTranslator::Texture0);
    assert(units.boundTexture2D() == unitTextures[0]);
    units.deleteTextures(1, &unitTextures[0]);
    assert(units.boundTexture2D() == 0);
    units.activeTexture(Gd22081GlesTextureTranslator::Texture0 + 1);
    assert(units.boundTexture2D() == unitTextures[1]);
    units.activeTexture(Gd22081GlesTextureTranslator::Texture0 +
                        Gd22081GlesTextureTranslator::MinimumTextureUnits);
    assert(units.getError() == Gd22081GlesTextureTranslator::InvalidEnum);
    return 0;
}
