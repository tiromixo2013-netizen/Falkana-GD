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
    // Validate the complete frame before mutating any sprite. The original
    // custom-tag/frame replacement path has not yet been ported, so reject it
    // explicitly instead of displaying a stale texture with new transforms.
    // Also reject duplicate sprite_N indices: silently applying two records
    // to one Sprite would make the result depend on plist/map iteration order.
    std::vector<bool> active(parts.size(), false);
    for (const auto& description : frame) {
        if (description.partIndex < 0 ||
            static_cast<std::size_t>(description.partIndex) >= parts.size()) {
            error = "part index is outside the initialized part array: " +
                    description.frameName + "/" + description.partKey;
            return false;
        }
        const auto index = static_cast<std::size_t>(description.partIndex);
        if (!parts[index]) {
            error = "initialized part sprite is null: " +
                    description.frameName + "/" + description.partKey;
            return false;
        }
        if (active[index]) {
            error = "duplicate part index in one animation frame: " +
                    description.frameName + "/" + description.partKey;
            return false;
        }
        if (description.usesCustomTag) {
            error = "custom part-frame replacement is not yet supported: " +
                    description.frameName + "/" + description.partKey;
            return false;
        }
        active[index] = true;
    }

    for (const auto& description : frame) {
        const auto index = static_cast<std::size_t>(description.partIndex);
        apply(*parts[index], description);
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
