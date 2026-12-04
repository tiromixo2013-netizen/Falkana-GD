#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace falkana::gameplay {

// Parses the already-decompressed Geometry Dash object stream.
// Each object is a comma-separated sequence of numeric-key/value pairs;
// objects are separated by semicolons. Values are preserved verbatim so
// unknown/newer GD 2.2 properties are not discarded.
struct GdLevelObject {
    std::unordered_map<int, std::string> properties;

    std::optional<std::string_view> value(int key) const noexcept;
    std::optional<int> integer(int key) const noexcept;
    std::optional<double> number(int key) const noexcept;
    std::optional<double> x() const noexcept { return number(2); }
    std::optional<double> y() const noexcept { return number(3); }
    std::optional<int> objectId() const noexcept { return integer(1); }
};

struct GdLevelParseResult {
    std::vector<GdLevelObject> objects;
    std::size_t errorOffset{0};
    std::string error;
    explicit operator bool() const noexcept { return error.empty(); }
};

class GdLevelObjectStream final {
public:
    static GdLevelParseResult parse(std::string_view decodedStream);
};

} // namespace falkana::gameplay
