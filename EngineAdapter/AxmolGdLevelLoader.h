#pragma once

#include "GdLevelDocument.h"

namespace falkana::engine {

// Reads the original GD built-in level payload from Axmol's Content assets,
// decodes Base64+gzip, and returns the parsed metadata and object stream.
class AxmolGdLevelLoader final {
public:
    static gameplay::GdLevelDocumentParseResult loadBuiltIn(int levelId);
};

} // namespace falkana::engine
