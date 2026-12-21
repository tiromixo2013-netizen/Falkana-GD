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
    static void apply(ax::Sprite& sprite, const Gd22PartFrame& frame);
};

} // namespace falkana::engine
