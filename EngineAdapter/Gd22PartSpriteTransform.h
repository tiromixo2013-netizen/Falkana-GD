#pragma once

#include "Gd22PartAnimationDescriptorLoader.h"

namespace ax {
class Sprite;
}

namespace falkana::engine {

class Gd22PartSpriteTransform final {
public:
    // Ports the transform operations proven in GD 2.2081
    // CCPartAnimSprite::transformSprite. Frame selection, part activation,
    // z-order/tag insertion, and ownership are intentionally handled elsewhere.
    // CCPartAnimSprite::initWithAnimDesc creates each CCSpritePart and
    // assigns its initial tag from the usedTextures entry.
    static void initializeTag(ax::Sprite& sprite, const Gd22UsedTexture& texture);
    static void apply(ax::Sprite& sprite, const Gd22PartFrame& frame);
};

} // namespace falkana::engine
