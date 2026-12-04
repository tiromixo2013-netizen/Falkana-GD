#pragma once

#include "GdLevelObjectStream.h"

#include <cstddef>
#include <string>
#include <string_view>
#include <unordered_map>

namespace falkana::gameplay {

struct GdLevelDocument {
    // Header metadata is retained verbatim; compound values (underscore-separated
    // key/value pairs) are deliberately not normalized or discarded.
    std::unordered_map<std::string, std::string> metadata;
    std::vector<GdLevelObject> objects;
};

struct GdLevelDocumentParseResult {
    GdLevelDocument document;
    std::size_t errorOffset{0};
    std::string error;
    explicit operator bool() const noexcept { return error.empty(); }
};

class GdLevelDocumentParser final {
public:
    static GdLevelDocumentParseResult parseDecoded(std::string_view decodedStream);
};

} // namespace falkana::gameplay
