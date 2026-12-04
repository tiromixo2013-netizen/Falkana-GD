#include "AxmolGdLevelLoader.h"

#include "GdLevelCodec.h"

#include "axmol/platform/FileUtils.h"

#include <string>

namespace falkana::engine {

gameplay::GdLevelDocumentParseResult AxmolGdLevelLoader::loadBuiltIn(int levelId) {
    gameplay::GdLevelDocumentParseResult result;
    if (levelId <= 0) {
        result.error = "built-in level ID must be positive";
        return result;
    }

    auto* fileUtils = ax::FileUtils::getInstance();
    if (!fileUtils) {
        result.error = "Axmol FileUtils is unavailable";
        return result;
    }

    const auto path = std::string("levels/") + std::to_string(levelId) + ".txt";
    const auto encoded = fileUtils->getStringFromFile(path);
    if (encoded.empty()) {
        result.error = "level asset not found or empty: " + path;
        return result;
    }

    const auto decoded = gameplay::GdLevelCodec::decode(encoded);
    if (!decoded) {
        result.error = path + ": " + decoded.error;
        return result;
    }

    result = gameplay::GdLevelDocumentParser::parseDecoded(decoded.decoded);
    if (!result)
        result.error = path + ": " + result.error;
    return result;
}

} // namespace falkana::engine
