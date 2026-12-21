#include "Gd22PartAnimationDescriptorLoader.h"

#include "axmol/base/Value.h"
#include "axmol/platform/FileUtils.h"

#include <cerrno>
#include <climits>
#include <cmath>
#include <cstdlib>
#include <string>
#include <string_view>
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

bool parseFloat(const ax::Value& value, float& output) {
    const std::string text = value.asString();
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

bool parseInt(const ax::Value& value, int& output) {
    const std::string text = value.asString();
    if (text.empty())
        return false;
    char* end = nullptr;
    errno = 0;
    const long parsed = std::strtol(text.c_str(), &end, 10);
    if (errno == ERANGE || end == text.c_str() || *end != '\0' ||
        parsed < INT_MIN || parsed > INT_MAX)
        return false;
    output = static_cast<int>(parsed);
    return true;
}

bool parseBool(const ax::Value& value, bool& output) {
    const std::string text = value.asString();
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

bool parsePair(const ax::Value& value, float& first, float& second) {
    std::string text = value.asString();
    const auto open = text.find('{');
    const auto comma = text.find(',', open == std::string::npos ? 0 : open + 1);
    const auto close = text.find('}', comma == std::string::npos ? 0 : comma + 1);
    if (open == std::string::npos || comma == std::string::npos || close == std::string::npos)
        return false;

    auto parseComponent = [](std::string component, float& out) {
        const auto begin = component.find_first_not_of(" \t\r\n");
        if (begin == std::string::npos)
            return false;
        const auto endPos = component.find_last_not_of(" \t\r\n");
        component = component.substr(begin, endPos - begin + 1);
        char* end = nullptr;
        errno = 0;
        const float parsed = std::strtof(component.c_str(), &end);
        if (errno == ERANGE || end == component.c_str() || *end != '\0' || !std::isfinite(parsed))
            return false;
        out = parsed;
        return true;
    };

    return parseComponent(text.substr(open + 1, comma - open - 1), first) &&
           parseComponent(text.substr(comma + 1, close - comma - 1), second);
}

bool requiredString(const ax::ValueMap& map, std::string_view key,
                    std::string& output, std::string& error) {
    const auto* value = findValue(map, key);
    if (!value || (output = value->asString()).empty()) {
        error = "missing/empty descriptor field: " + std::string(key);
        return false;
    }
    return true;
}

bool parseUsedTexture(const std::string& key, const ax::Value& value,
                      Gd22UsedTexture& output, std::string& error) {
    if (!isMap(value)) {
        error = "usedTextures entry is not a dictionary: " + key;
        return false;
    }
    const auto& fields = value.asValueMap();
    output.key = key;
    // The shipped usedTextures dictionary uses texture_N keys; only
    // animationContainer snapshots use sprite_N keys. Keep these namespaces
    // distinct while preserving the shared numeric part index.
    constexpr std::string_view prefix = "texture_";
    if (key.size() <= prefix.size() ||
        std::string_view(key).compare(0, prefix.size(), prefix) != 0) {
        error = "invalid usedTextures part key (expected texture_N): " + key;
        return false;
    }
    const std::string suffix = key.substr(prefix.size());
    char* indexEnd = nullptr;
    errno = 0;
    const long index = std::strtol(suffix.c_str(), &indexEnd, 10);
    if (errno == ERANGE || indexEnd == suffix.c_str() || *indexEnd != '\0' ||
        index < 0 || index > INT_MAX) {
        error = "invalid usedTextures part index: " + key;
        return false;
    }
    output.partIndex = static_cast<int>(index);
    if (!requiredString(fields, "texture", output.texture, error))
        return false;
    const auto* tag = findValue(fields, "tag");
    if (!tag || !parseInt(*tag, output.tag)) {
        error = "invalid/missing tag in usedTextures entry: " + key;
        return false;
    }
    if (const auto* custom = findValue(fields, "customID")) {
        output.customId = custom->asString();
        output.hasCustomId = !output.customId.empty();
        if (!output.hasCustomId) {
            error = "empty customID in usedTextures entry: " + key;
            return false;
        }
    }
    return true;
}

bool parsePartFrame(const std::string& frameName, const std::string& partKey,
                    const ax::Value& value, Gd22PartFrame& output,
                    std::string& error) {
    if (!isMap(value)) {
        error = "part frame entry is not a dictionary: " + frameName + "/" + partKey;
        return false;
    }
    const auto& fields = value.asValueMap();
    output.frameName = frameName;
    output.partKey = partKey;

    constexpr std::string_view prefix = "sprite_";
    if (partKey.size() <= prefix.size() ||
        std::string_view(partKey).compare(0, prefix.size(), prefix) != 0) {
        error = "invalid part-array key: " + frameName + "/" + partKey;
        return false;
    }
    const std::string suffix = partKey.substr(prefix.size());
    char* end = nullptr;
    errno = 0;
    const long index = std::strtol(suffix.c_str(), &end, 10);
    if (errno == ERANGE || end == suffix.c_str() || *end != '\0' ||
        index < 0 || index > INT_MAX) {
        error = "invalid part-array index: " + frameName + "/" + partKey;
        return false;
    }
    output.partIndex = static_cast<int>(index);

    if (!requiredString(fields, "texture", output.texture, error))
        return false;

    const auto* tag = findValue(fields, "tag");
    const auto* customTag = findValue(fields, "usesCustomTag");
    const auto* position = findValue(fields, "position");
    const auto* scale = findValue(fields, "scale");
    const auto* rotation = findValue(fields, "rotation");
    const auto* flipped = findValue(fields, "flipped");
    const auto* zValue = findValue(fields, "zValue");

    if (!tag || !parseInt(*tag, output.tag) ||
        !customTag || !parseBool(*customTag, output.usesCustomTag) ||
        !position || !parsePair(*position, output.positionX, output.positionY) ||
        !scale || !parsePair(*scale, output.scaleX, output.scaleY) ||
        !rotation || !parseFloat(*rotation, output.rotationDegrees) ||
        !flipped) {
        error = "invalid required transform field in " + frameName + "/" + partKey;
        return false;
    }

    float flipX = 0.0f;
    float flipY = 0.0f;
    if (!parsePair(*flipped, flipX, flipY) || !zValue || !parseInt(*zValue, output.zValue)) {
        error = "invalid flipped/zValue field in " + frameName + "/" + partKey;
        return false;
    }
    output.flippedX = flipX != 0.0f;
    output.flippedY = flipY != 0.0f;
    return true;
}

} // namespace

bool Gd22PartAnimationDescriptorLoader::loadFromFile(
    std::string_view plistPath,
    Gd22PartAnimationDescriptor& output,
    std::string& error) {
    output = {};
    error.clear();
    if (plistPath.empty()) {
        error = "descriptor plist path is empty";
        return false;
    }

    auto* fileUtils = ax::FileUtils::getInstance();
    if (!fileUtils) {
        error = "Axmol FileUtils is unavailable";
        return false;
    }

    // Some shipped GD descriptors start with CR/LF before the XML declaration.
    // Strip only leading whitespace/BOM, preserving the plist payload itself.
    std::string bytes = fileUtils->getStringFromFile(plistPath);
    if (bytes.empty()) {
        error = "could not read animation descriptor: " + std::string(plistPath);
        return false;
    }
    std::size_t start = 0;
    if (bytes.size() >= 3 &&
        static_cast<unsigned char>(bytes[0]) == 0xEF &&
        static_cast<unsigned char>(bytes[1]) == 0xBB &&
        static_cast<unsigned char>(bytes[2]) == 0xBF)
        start = 3;
    while (start < bytes.size() &&
           (bytes[start] == ' ' || bytes[start] == '\t' ||
            bytes[start] == '\r' || bytes[start] == '\n'))
        ++start;
    if (start >= bytes.size()) {
        error = "animation descriptor contains no plist payload";
        return false;
    }

    const auto root = fileUtils->getValueMapFromData(
        bytes.data() + start, static_cast<int>(bytes.size() - start));
    const auto* usedValue = findValue(root, "usedTextures");
    const auto* containerValue = findValue(root, "animationContainer");
    if (!usedValue || !isMap(*usedValue) || !containerValue || !isMap(*containerValue)) {
        error = "descriptor must contain usedTextures and animationContainer dictionaries";
        return false;
    }

    Gd22PartAnimationDescriptor parsed;
    const auto& used = usedValue->asValueMap();
    parsed.usedTextures.reserve(used.size());
    for (const auto& [key, value] : used) {
        Gd22UsedTexture item;
        if (!parseUsedTexture(key, value, item, error))
            return false;
        parsed.usedTextures.emplace_back(std::move(item));
    }

    const auto& container = containerValue->asValueMap();
    parsed.frames.reserve(container.size() * 7);
    for (const auto& [frameName, partsValue] : container) {
        if (!isMap(partsValue)) {
            error = "animationContainer frame is not a dictionary: " + frameName;
            return false;
        }
        const auto& parts = partsValue.asValueMap();
        for (const auto& [partKey, partValue] : parts) {
            Gd22PartFrame frame;
            if (!parsePartFrame(frameName, partKey, partValue, frame, error))
                return false;

            const auto index = parsed.frames.size();
            parsed.frameIndex.emplace(frameName + "/" + partKey, index);
            parsed.frames.emplace_back(std::move(frame));
        }
    }

    if (parsed.usedTextures.empty() || parsed.frames.empty()) {
        error = "descriptor has no used textures or part-frame records";
        return false;
    }
    output = std::move(parsed);
    return true;
}

} // namespace falkana::engine
