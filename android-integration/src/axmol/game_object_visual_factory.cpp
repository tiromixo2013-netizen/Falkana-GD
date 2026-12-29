#include "falkana/axmol/game_object_visual_factory.hpp"

namespace falkana::axmol_adapter {

CreatedGameObjectVisual createGameObjectVisual(
    ax::Node& parent,
    std::uint64_t logicalHandle,
    const gameplay::GameObjectFactoryPlan& plan,
    const GameObjectAssetResolver& resolveAsset,
    GameObjectVisualRegistry& visuals) {
    if (logicalHandle == 0 ||
        plan.status != gameplay::GameObjectFactoryPlanStatus::ready ||
        plan.factoryKey <= 0 || !resolveAsset ||
        visuals.resolve(logicalHandle) != nullptr) {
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

    // Bind by logical identity before scene attachment. No pointer-to-integer
    // conversion is permitted to leak into gameplay object registration.
    if (!visuals.bind(logicalHandle, sprite)) return {};

    parent.addChild(sprite, plan.fields.zOrder.value_or(0));
    return {sprite, logicalHandle};
}

} // namespace falkana::axmol_adapter
