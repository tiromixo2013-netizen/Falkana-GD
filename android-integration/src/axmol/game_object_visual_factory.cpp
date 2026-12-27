#include "falkana/axmol/game_object_visual_factory.hpp"

#include <cstdint>
#include <utility>

namespace falkana::axmol_adapter {

CreatedGameObjectVisual createGameObjectVisual(
    ax::Node& parent,
    const gameplay::GameObjectFactoryPlan& plan,
    const GameObjectAssetResolver& resolveAsset) {
    if (plan.status != gameplay::GameObjectFactoryPlanStatus::ready ||
        plan.factoryKey <= 0 || !resolveAsset) {
        return {};
    }

    const auto asset = resolveAsset(plan.factoryKey);
    if (!asset || asset->empty()) return {};

    auto* sprite = ax::Sprite::create(*asset);
    if (!sprite) return {};

    sprite->setPosition(plan.transform.x, plan.transform.y);
    sprite->setFlippedX(plan.transform.flipX);
    sprite->setFlippedY(plan.transform.flipY);
    sprite->setRotation(plan.transform.rotation);
    sprite->setScale(
        plan.fields.scaleX.value_or(1.0F),
        plan.fields.scaleY.value_or(1.0F));

    const int zOrder = plan.fields.zOrder.value_or(0);
    parent.addChild(sprite, zOrder);

    const auto handle = static_cast<std::uint64_t>(
        reinterpret_cast<std::uintptr_t>(sprite));
    return {sprite, handle};
}

} // namespace falkana::axmol_adapter
