#pragma once

#include "Gd22PartAnimationDescriptorLoader.h"

#include <string>
#include <vector>

namespace ax {
class Node;
class Sprite;
}

namespace falkana::engine {

class Gd22PartSpriteTransform final {
public:
    // Mirrors CCPartAnimSprite::initWithAnimDesc: set the initial tag,
    // add the part to its owner at z=0 with that tag, then hide it.
    static void attachInitialPart(ax::Node& owner, ax::Sprite& sprite,
                                  const Gd22UsedTexture& texture);

    // Applies the original transformSprite operations to one active part.
    static void apply(ax::Sprite& sprite, const Gd22PartFrame& frame);

    // Mirrors setDisplayFrame's lifecycle order:
    // transform listed parts first, then hide all parts not referenced.
    static bool applyFrame(const std::vector<ax::Sprite*>& parts,
                           const std::vector<Gd22PartFrame>& frame,
                           std::string& error);
};

} // namespace falkana::engine
