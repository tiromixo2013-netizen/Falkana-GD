#pragma once

#include <string>
#include <string_view>
#include <vector>

namespace falkana::engine {

struct Gd22AnimationEntry final {
    std::string name;
    float delaySeconds = 0.0f;
    int frameCount = 0;
    int priority = 0;
    bool looped = false;
    bool other = false;
    bool usesParts = false;
    bool spawn = false;
    bool dontPlayNext = false;
    std::string animationFrameName;
    std::string singleFrame;
    std::string sound;
    float soundDelaySeconds = 0.0f;

    bool hasDelay = false;
    bool hasFrameCount = false;
    bool hasPriority = false;
    bool hasLooped = false;
    bool hasOther = false;
    bool hasUsesParts = false;
    bool hasSpawn = false;
    bool hasDontPlayNext = false;
    bool hasAnimationFrameName = false;
    bool hasSingleFrame = false;
    bool hasSound = false;
    bool hasSoundDelay = false;
};

struct Gd22AnimationSetDefinition final {
    std::string objectName;
    std::string animationDescriptionFile;
    std::string spriteSheet;
    std::string defaultAnimation;
    bool useFrameByFrame = false;
    bool usePartAnimation = false;
    std::vector<Gd22AnimationEntry> animations;
};

class Gd22AnimationDefinitionLoader final {
public:
    // Reads one named entry from the original GD objectDefinitions.plist.
    // This is data decoding only; it does not create Axmol nodes or actions.
    static bool loadFromFile(std::string_view plistPath,
                             std::string_view objectName,
                             Gd22AnimationSetDefinition& output,
                             std::string& error);
};

} // namespace falkana::engine
