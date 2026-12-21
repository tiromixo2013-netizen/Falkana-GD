#include "Gd22PartAnimationNode.h"

#include "Gd22PartSpriteTransform.h"
#include "Gd22AnimationDefinitionLoader.h"
#include "axmol/2d/Sprite.h"
#include "axmol/2d/SpriteFrameCache.h"

#include <new>
#include <string>
#include <utility>
#include <vector>

namespace falkana::engine {

Gd22PartAnimationNode* Gd22PartAnimationNode::createFromObjectDefinition(
    std::string_view objectDefinitionsPath, std::string_view objectName,
    std::string& error) {
    error.clear();
    Gd22AnimationSetDefinition definition;
    if (!Gd22AnimationDefinitionLoader::loadFromFile(
            objectDefinitionsPath, objectName, definition, error))
        return nullptr;

    // Do not silently treat an ordinary frame-by-frame object as a
    // CCPartAnimSprite. The original object definition's usePA flag is the
    // explicit discriminator for this adapter.
    if (!definition.usePartAnimation) {
        error = "object definition does not enable part animation (usePA): " +
                std::string(objectName);
        return nullptr;
    }

    auto* frameCache = ax::SpriteFrameCache::getInstance();
    if (!frameCache) {
        error = "Axmol SpriteFrameCache is unavailable";
        return nullptr;
    }
    if (!frameCache->isSpriteFramesWithFileLoaded(definition.spriteSheet))
        frameCache->addSpriteFramesWithFile(definition.spriteSheet);

    auto* node = createFromDescriptor(definition.animationDescriptionFile, error);
    if (!node)
        return nullptr;
    node->_animationDefinition = std::move(definition);
    return node;
}

Gd22PartAnimationNode* Gd22PartAnimationNode::createFromDescriptor(
    std::string_view descriptorPath, std::string& error) {
    error.clear();
    auto* node = new (std::nothrow) Gd22PartAnimationNode();
    if (!node) {
        error = "could not allocate part-animation node";
        return nullptr;
    }
    if (!node->initFromDescriptor(descriptorPath, error)) {
        node->release();
        return nullptr;
    }
    node->autorelease();
    return node;
}

bool Gd22PartAnimationNode::initFromDescriptor(
    std::string_view descriptorPath, std::string& error) {
    if (!ax::Node::init())
        return false;

    if (!Gd22PartAnimationDescriptorLoader::loadFromFile(
            descriptorPath, _descriptor, error))
        return false;

    auto* frameCache = ax::SpriteFrameCache::getInstance();
    if (!frameCache) {
        error = "Axmol SpriteFrameCache is unavailable";
        return false;
    }

    _parts.resize(_descriptor.usedTextures.size(), nullptr);
    for (const auto& usedTexture : _descriptor.usedTextures) {
        if (usedTexture.partIndex < 0 ||
            static_cast<std::size_t>(usedTexture.partIndex) >= _parts.size()) {
            error = "usedTextures part index is outside initialized part storage: " + usedTexture.key;
            return false;
        }
        const auto index = static_cast<std::size_t>(usedTexture.partIndex);
        if (_parts[index]) {
            error = "duplicate usedTextures part index: " + usedTexture.key;
            return false;
        }
        if (usedTexture.texture.empty()) {
            error = "empty initial sprite-frame name in usedTextures: " + usedTexture.key;
            return false;
        }
        if (!frameCache->getSpriteFrameByName(usedTexture.texture)) {
            error = "Axmol sprite frame is not registered: " + usedTexture.texture;
            return false;
        }
    }

    // Build by the original sprite_N index, never by map iteration order.
    // Lexicographic map order would put sprite_10 before sprite_2.
    for (const auto& usedTexture : _descriptor.usedTextures) {
        const auto index = static_cast<std::size_t>(usedTexture.partIndex);
        auto* sprite = ax::Sprite::createWithSpriteFrameName(usedTexture.texture);
        if (!sprite) {
            error = "could not instantiate Axmol sprite frame: " + usedTexture.texture;
            return false;
        }
        Gd22PartSpriteTransform::attachInitialPart(*this, *sprite, usedTexture);
        _parts[index] = sprite;
    }
    for (std::size_t i = 0; i < _parts.size(); ++i) {
        if (!_parts[i]) {
            error = "usedTextures has a gap in original sprite_N indices";
            return false;
        }
    }

    for (std::size_t i = 0; i < _descriptor.frames.size(); ++i) {
        const auto& record = _descriptor.frames[i];
        _frameRecords[record.frameName].push_back(i);
    }

    if (_parts.empty() || _frameRecords.empty()) {
        error = "part-animation descriptor produced no initialized parts or frame snapshots";
        return false;
    }
    return true;
}

bool Gd22PartAnimationNode::setDisplayFrame(
    std::string_view frameName, std::string& error) {
    error.clear();
    if (frameName.empty()) {
        error = "part-animation frame name is empty";
        return false;
    }

    const auto found = _frameRecords.find(std::string(frameName));
    if (found == _frameRecords.end()) {
        error = "part-animation frame snapshot was not found: " + std::string(frameName);
        return false;
    }

    std::vector<Gd22PartFrame> snapshot;
    snapshot.reserve(found->second.size());
    for (const auto index : found->second) {
        if (index >= _descriptor.frames.size()) {
            error = "part-animation frame index is outside descriptor storage";
            return false;
        }
        snapshot.push_back(_descriptor.frames[index]);
    }

    // applyFrame validates the entire snapshot before touching any Sprite,
    // then preserves the original transform-all / hide-inactive order.
    return Gd22PartSpriteTransform::applyFrame(_parts, snapshot, error);
}

} // namespace falkana::engine
