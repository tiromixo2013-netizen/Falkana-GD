#pragma once

#include "Gd22PartAnimationDescriptorLoader.h"
#include "Gd22AnimationDefinitionLoader.h"
#include "axmol/scene/Node.h"

#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace ax {
class Sprite;
}

namespace falkana::engine {

// Runtime Axmol counterpart for the verified non-custom CCPartAnimSprite path.
// Can load its atlas from a GD object definition or use preloaded frames directly.
class Gd22PartAnimationNode final : public ax::Node {
public:
    static Gd22PartAnimationNode* createFromDescriptor(
        std::string_view descriptorPath, std::string& error);
    static Gd22PartAnimationNode* createFromObjectDefinition(
        std::string_view objectDefinitionsPath, std::string_view objectName,
        std::string& error);

    const Gd22AnimationSetDefinition& animationDefinition() const noexcept {
        return _animationDefinition;
    }

    bool setDisplayFrame(std::string_view frameName, std::string& error);

    const Gd22PartAnimationDescriptor& descriptor() const noexcept {
        return _descriptor;
    }
    std::size_t partCount() const noexcept { return _parts.size(); }

private:
    bool initFromDescriptor(std::string_view descriptorPath, std::string& error);

    Gd22AnimationSetDefinition _animationDefinition;
    Gd22PartAnimationDescriptor _descriptor;
    std::vector<ax::Sprite*> _parts;
    std::unordered_map<std::string, std::vector<std::size_t>> _frameRecords;
};

} // namespace falkana::engine
