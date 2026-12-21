#pragma once

#include <cstddef>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace falkana::engine {

struct Gd22UsedTexture final {
    std::string key;
    std::string texture;
    int partIndex = -1;
    int tag = 0;
    bool hasCustomId = false;
    std::string customId;
};

struct Gd22PartFrame final {
    std::string frameName;
    std::string partKey;
    int partIndex = -1;
    std::string texture;
    int tag = 0;
    bool usesCustomTag = false;
    float positionX = 0.0f;
    float positionY = 0.0f;
    float scaleX = 1.0f;
    float scaleY = 1.0f;
    float rotationDegrees = 0.0f;
    bool flippedX = false;
    bool flippedY = false;
    int zValue = 0;
};

struct Gd22PartAnimationDescriptor final {
    std::vector<Gd22UsedTexture> usedTextures;
    std::vector<Gd22PartFrame> frames;
    std::unordered_map<std::string, std::size_t> frameIndex;
};

class Gd22PartAnimationDescriptorLoader final {
public:
    // Parses the original *_AnimDesc.plist format. No Cocos pointers or
    // Axmol scene objects are created by this data-only loader.
    static bool loadFromFile(std::string_view plistPath,
                             Gd22PartAnimationDescriptor& output,
                             std::string& error);
};

} // namespace falkana::engine
