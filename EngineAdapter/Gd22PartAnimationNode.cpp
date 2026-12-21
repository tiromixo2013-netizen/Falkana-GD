#include "Gd22PartAnimationNode.h"

#include "Gd22PartSpriteTransform.h"
#include "axmol/2d/Sprite.h"
#include "axmol/2d/SpriteFrameCache.h"

#include <new>
#include <string>
#include <utility>
#include <vector>

namespace falkana::engine {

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

    _parts.reserve(_descriptor.usedTextures.size());
    for (const auto& usedTexture : _descriptor.usedTextures) {
        if (usedTexture.texture.empty()) {
            error = "empty initial sprite-frame name in usedTextures: " + usedTexture.key;
            return false;
        }

        auto* sprite = ax::Sprite::createWithSpriteFrameName(usedTexture.texture);
        if (!sprite) {
            error = "Axmol sprite frame is not registered: " + usedTexture.texture;
            return false;
        }

        Gd22PartSpriteTransform::attachInitialPart(*this, *sprite, usedTexture);
        _parts.push_back(sprite);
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
