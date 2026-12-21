#include "Gd22PartSpriteTransform.h"

#include "axmol/2d/Sprite.h"
#include "axmol/math/Vec2.h"
#include "axmol/scene/Node.h"

namespace falkana::engine {

void Gd22PartSpriteTransform::attachInitialPart(
    ax::Node& owner, ax::Sprite& sprite, const Gd22UsedTexture& texture) {
    sprite.setTag(texture.tag);
    owner.addChild(&sprite, 0, texture.tag);
    sprite.setVisible(false);
}

void Gd22PartSpriteTransform::apply(ax::Sprite& sprite, const Gd22PartFrame& frame) {
    sprite.stopAllActions();
    sprite.setPosition(ax::Vec2(frame.positionX, frame.positionY));
    sprite.setScaleX(frame.flippedX ? -frame.scaleX : frame.scaleX);
    sprite.setScaleY(frame.flippedY ? -frame.scaleY : frame.scaleY);
    sprite.setRotation(frame.rotationDegrees);
    sprite.setLocalZOrder(frame.zValue);
    sprite.setVisible(true);
}

bool Gd22PartSpriteTransform::applyFrame(
    const std::vector<ax::Sprite*>& parts,
    const std::vector<Gd22PartFrame>& frame,
    std::string& error) {
    error.clear();
    std::vector<bool> active(parts.size(), false);

    for (const auto& description : frame) {
        if (description.partIndex < 0 ||
            static_cast<std::size_t>(description.partIndex) >= parts.size()) {
            error = "part index is outside the initialized part array: " +
                    description.frameName + "/" + description.partKey;
            return false;
        }

        auto* sprite = parts[static_cast<std::size_t>(description.partIndex)];
        if (!sprite) {
            error = "initialized part sprite is null: " +
                    description.frameName + "/" + description.partKey;
            return false;
        }

        apply(*sprite, description);
        active[static_cast<std::size_t>(description.partIndex)] = true;
    }

    // Original setDisplayFrame calls hideInactive only after every
    // SpriteDescription has been transformed.
    for (std::size_t i = 0; i < parts.size(); ++i) {
        if (parts[i] && !active[i])
            parts[i]->setVisible(false);
    }
    return true;
}

} // namespace falkana::engine
