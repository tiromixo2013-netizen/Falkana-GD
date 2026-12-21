#include "Gd22AnimationDefinitionLoader.h"

#include "axmol/base/Value.h"
#include "axmol/platform/FileUtils.h"

#include <cerrno>
#include <climits>
#include <cmath>
#include <cstdlib>
#include <string>
#include <utility>

namespace falkana::engine {
namespace {

bool isMap(const ax::Value& value) {
    return value.getTypeFamily() == ax::Value::Type::MAP;
}

const ax::Value* findValue(const ax::ValueMap& values, std::string_view key) {
    const auto it = values.find(std::string(key));
    return it == values.end() ? nullptr : &it->second;
}

bool readString(const ax::ValueMap& values,
                std::string_view key,
                std::string& output,
                bool required,
                std::string& error) {
    const auto* value = findValue(values, key);
    if (!value) {
        if (required) {
            error = "missing required key: " + std::string(key);
            return false;
        }
        output.clear();
        return true;
    }

    output = value->asString();
    if (required && output.empty()) {
        error = "required string is empty: " + std::string(key);
        return false;
    }
    return true;
}

bool parseFloatValue(const ax::Value& value, float& output) {
    const auto text = value.asString();
    if (text.empty())
        return false;

    char* end = nullptr;
    errno = 0;
    const float parsed = std::strtof(text.c_str(), &end);
    if (errno == ERANGE || end == text.c_str() || *end != '\0' || !std::isfinite(parsed))
        return false;

    output = parsed;
    return true;
}

bool parseIntValue(const ax::Value& value, int& output) {
    const auto text = value.asString();
    if (text.empty())
        return false;

    char* end = nullptr;
    errno = 0;
    const long parsed = std::strtol(text.c_str(), &end, 10);
    if (errno == ERANGE || end == text.c_str() || *end != '\0' ||
        parsed < static_cast<long>(INT_MIN) || parsed > static_cast<long>(INT_MAX))
        return false;

    output = static_cast<int>(parsed);
    return true;
}

bool parseBoolValue(const ax::Value& value, bool& output) {
    const auto text = value.asString();
    if (text == "1" || text == "true" || text == "TRUE") {
        output = true;
        return true;
    }
    if (text == "0" || text == "false" || text == "FALSE") {
        output = false;
        return true;
    }
    return false;
}

template <typename Parser, typename T>
bool readOptional(const ax::ValueMap& values,
                  std::string_view key,
                  T& output,
                  bool& present,
                  Parser parser,
                  std::string& error) {
    const auto* value = findValue(values, key);
    present = value != nullptr;
    if (!value)
        return true;
    if (!parser(*value, output)) {
        error = "invalid value for key: " + std::string(key);
        return false;
    }
    return true;
}

bool readOptionalString(const ax::ValueMap& values,
                        std::string_view key,
                        std::string& output,
                        bool& present) {
    const auto* value = findValue(values, key);
    present = value != nullptr;
    output = value ? value->asString() : std::string{};
    return !present || !output.empty();
}

bool parseAnimation(const std::string& name,
                    const ax::Value& value,
                    Gd22AnimationEntry& output,
                    std::string& error) {
    if (name.empty() || !isMap(value)) {
        error = "animation entry is not a dictionary: " + name;
        return false;
    }

    const auto& fields = value.asValueMap();
    output.name = name;

    if (!readOptional(fields, "delay", output.delaySeconds, output.hasDelay,
                      parseFloatValue, error) ||
        !readOptional(fields, "frames", output.frameCount, output.hasFrameCount,
                      parseIntValue, error) ||
        !readOptional(fields, "prio", output.priority, output.hasPriority,
                      parseIntValue, error) ||
        !readOptional(fields, "looped", output.looped, output.hasLooped,
                      parseBoolValue, error) ||
        !readOptional(fields, "other", output.other, output.hasOther,
                      parseBoolValue, error) ||
        !readOptional(fields, "usesParts", output.usesParts, output.hasUsesParts,
                      parseBoolValue, error) ||
        !readOptional(fields, "spawn", output.spawn, output.hasSpawn,
                      parseBoolValue, error) ||
        !readOptional(fields, "dontPlayNext", output.dontPlayNext, output.hasDontPlayNext,
                      parseBoolValue, error) ||
        !readOptional(fields, "soundDelay", output.soundDelaySeconds, output.hasSoundDelay,
                      parseFloatValue, error))
        return false;

    if (!readOptionalString(fields, "animFrameName", output.animationFrameName,
                            output.hasAnimationFrameName)) {
        error = "empty animFrameName in animation: " + name;
        return false;
    }
    if (!readOptionalString(fields, "singleFrame", output.singleFrame,
                            output.hasSingleFrame)) {
        error = "empty singleFrame in animation: " + name;
        return false;
    }
    if (!readOptionalString(fields, "sound", output.sound, output.hasSound)) {
        error = "empty sound in animation: " + name;
        return false;
    }

    if (output.hasDelay && output.delaySeconds < 0.0f) {
        error = "negative animation delay: " + name;
        return false;
    }
    if (output.hasFrameCount && output.frameCount <= 0) {
        error = "non-positive frame count: " + name;
        return false;
    }
    if (output.hasSoundDelay && output.soundDelaySeconds < 0.0f) {
        error = "negative sound delay: " + name;
        return false;
    }
    return true;
}

} // namespace

bool Gd22AnimationDefinitionLoader::loadFromFile(
    std::string_view plistPath,
    std::string_view objectName,
    Gd22AnimationSetDefinition& output,
    std::string& error) {
    output = {};
    error.clear();

    if (plistPath.empty() || objectName.empty()) {
        error = "plist path and object name must be non-empty";
        return false;
    }

    auto* fileUtils = ax::FileUtils::getInstance();
    if (!fileUtils) {
        error = "Axmol FileUtils is unavailable";
        return false;
    }

    const auto root = fileUtils->getValueMapFromFile(plistPath);
    if (root.empty()) {
        error = "could not read object definitions plist: " + std::string(plistPath);
        return false;
    }

    const auto* objectValue = findValue(root, objectName);
    if (!objectValue || !isMap(*objectValue)) {
        error = "object definition not found: " + std::string(objectName);
        return false;
    }

    const auto& object = objectValue->asValueMap();
    Gd22AnimationSetDefinition parsed;
    parsed.objectName = std::string(objectName);

    if (!readString(object, "animDesc", parsed.animationDescriptionFile, true, error) ||
        !readString(object, "spriteSheet", parsed.spriteSheet, true, error) ||
        !readString(object, "defaultAnimation", parsed.defaultAnimation, true, error))
        return false;

    const auto* useFbf = findValue(object, "useFBF");
    if (useFbf && !parseBoolValue(*useFbf, parsed.useFrameByFrame)) {
        error = "invalid useFBF flag in object: " + parsed.objectName;
        return false;
    }
    const auto* usePa = findValue(object, "usePA");
    if (usePa && !parseBoolValue(*usePa, parsed.usePartAnimation)) {
        error = "invalid usePA flag in object: " + parsed.objectName;
        return false;
    }

    const auto* animationsValue = findValue(object, "animations");
    if (!animationsValue || !isMap(*animationsValue)) {
        error = "animations dictionary missing for object: " + parsed.objectName;
        return false;
    }

    const auto& animations = animationsValue->asValueMap();
    parsed.animations.reserve(animations.size());
    bool foundDefault = false;
    for (const auto& [name, value] : animations) {
        Gd22AnimationEntry entry;
        if (!parseAnimation(name, value, entry, error))
            return false;
        foundDefault = foundDefault || name == parsed.defaultAnimation;
        parsed.animations.emplace_back(std::move(entry));
    }

    if (parsed.animations.empty()) {
        error = "object has no animation definitions: " + parsed.objectName;
        return false;
    }
    if (!foundDefault) {
        error = "default animation is not defined: " + parsed.defaultAnimation;
        return false;
    }

    output = std::move(parsed);
    return true;
}

} // namespace falkana::engine
