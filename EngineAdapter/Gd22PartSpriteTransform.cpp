#include "Gd22PartSpriteTransform.h"

#include "axmol/2d/Sprite.h"
#include "axmol/math/Vec2.h"

namespace falkana::engine {

void Gd22PartSpriteTransform::apply(ax::Sprite& sprite, const Gd22PartFrame& frame) {
    sprite.stopAllActions();
    sprite.setPosition(ax::Vec2(frame.positionX, frame.positionY));
    sprite.setScaleX(frame.flippedX ? -frame.scaleX : frame.scaleX);
    sprite.setScaleY(frame.flippedY ? -frame.scaleY : frame.scaleY);
    sprite.setRotation(frame.rotationDegrees);
}

} // namespace falkana::engine
