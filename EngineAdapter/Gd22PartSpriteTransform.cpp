#include "Gd22PartSpriteTransform.h"

#include "axmol/2d/Sprite.h"
#include "axmol/math/Vec2.h"

namespace falkana::engine {

void Gd22PartSpriteTransform::initializeTag(ax::Sprite& sprite, const Gd22UsedTexture& texture) {
    sprite.setTag(texture.tag);
}

void Gd22PartSpriteTransform::apply(ax::Sprite& sprite, const Gd22PartFrame& frame) {
    sprite.stopAllActions();
    sprite.setPosition(ax::Vec2(frame.positionX, frame.positionY));
    sprite.setScaleX(frame.flippedX ? -frame.scaleX : frame.scaleX);
    sprite.setScaleY(frame.flippedY ? -frame.scaleY : frame.scaleY);
    sprite.setRotation(frame.rotationDegrees);
    // SpriteDescription::zValue is the child's local z-order (+0x54).
    sprite.setLocalZOrder(frame.zValue);
}

} // namespace falkana::engine
