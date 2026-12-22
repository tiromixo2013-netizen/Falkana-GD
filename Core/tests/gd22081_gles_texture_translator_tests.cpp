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

    const std::array<std::uint8_t, 16> rgba{
        255, 0, 0, 255, 0, 255, 0, 255,
        0, 0, 255, 255, 255, 255, 255, 255
    };
    gl.texImage2D(Gd22081GlesTextureTranslator::Texture2D, 0,
        static_cast<std::int32_t>(Gd22081GlesTextureTranslator::RGBA),
        2, 2, 0, Gd22081GlesTextureTranslator::RGBA,
        Gd22081GlesTextureTranslator::UnsignedByte, rgba.data());
    assert(gl.getError() == Gd22081GlesTextureTranslator::NoError);
    assert(bridge.pending() == 2);

    TextureCaptureSink sink;
    assert(bridge.flush(sink));
    assert(sink.commands.size() == 2);
    assert(sink.commands[0].type == GraphicsCommandType::CreateTexture);
    assert(sink.commands[0].object == texture);
    assert(sink.commands[0].args[0] == 2);
    assert(sink.commands[0].args[1] == 2);
    assert(sink.commands[0].args[5] == Gd22081GlesTextureTranslator::FalkanaRgba8);
    assert(sink.commands[1].type == GraphicsCommandType::UploadTexture);
    assert(sink.commands[1].payload.size() == rgba.size());

    gl.texImage2D(Gd22081GlesTextureTranslator::Texture2D, 0,
        static_cast<std::int32_t>(Gd22081GlesTextureTranslator::RGBA),
        2, 2, 0, Gd22081GlesTextureTranslator::RGBA,
        Gd22081GlesTextureTranslator::UnsignedByte, nullptr);
    assert(gl.getError() == Gd22081GlesTextureTranslator::NoError);
    assert(bridge.pending() == 1); // Null pixel data allocates storage only.
    assert(bridge.flush(sink));
    assert(sink.commands.back().type == GraphicsCommandType::CreateTexture);
    assert(sink.commands.back().payload.empty());

    gl.texImage2D(Gd22081GlesTextureTranslator::Texture2D, 0,
        static_cast<std::int32_t>(Gd22081GlesTextureTranslator::RGBA),
        2, 2, 0, Gd22081GlesTextureTranslator::RGBA, 0x1401u, rgba.data());
    assert(gl.getError() == Gd22081GlesTextureTranslator::InvalidEnum);

    gl.deleteTextures(1, &texture);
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
