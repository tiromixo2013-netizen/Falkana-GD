#include "GdLevelObjectStream.h"

#include <charconv>
#include <cmath>
#include <cstdlib>
#include <limits>

namespace falkana::gameplay {
namespace {
std::string_view trim(std::string_view s) noexcept {
    while (!s.empty() && (s.front() == ' ' || s.front() == '\t' ||
                           s.front() == '\r' || s.front() == '\n'))
        s.remove_prefix(1);
    while (!s.empty() && (s.back() == ' ' || s.back() == '\t' ||
                           s.back() == '\r' || s.back() == '\n'))
        s.remove_suffix(1);
    return s;
}
}

std::optional<std::string_view> GdLevelObject::value(int key) const noexcept {
    const auto it = properties.find(key);
    if (it == properties.end())
        return std::nullopt;
    return std::string_view(it->second);
}

std::optional<int> GdLevelObject::integer(int key) const noexcept {
    const auto text = value(key);
    if (!text || text->empty())
        return std::nullopt;
    int result{};
    const auto parsed = std::from_chars(text->data(), text->data() + text->size(), result);
    if (parsed.ec != std::errc{} || parsed.ptr != text->data() + text->size())
        return std::nullopt;
    return result;
}

std::optional<double> GdLevelObject::number(int key) const noexcept {
    const auto text = value(key);
    if (!text || text->empty())
        return std::nullopt;
    char* end = nullptr;
    const double result = std::strtod(text->data(), &end);
    if (end != text->data() + text->size() || !std::isfinite(result))
        return std::nullopt;
    return result;
}

GdLevelParseResult GdLevelObjectStream::parse(std::string_view stream) {
    GdLevelParseResult result;
    std::size_t objectStart = 0;

    while (objectStart < stream.size()) {
        while (objectStart < stream.size() &&
               (stream[objectStart] == ';' || stream[objectStart] == ' ' ||
                stream[objectStart] == '\n' || stream[objectStart] == '\r' ||
                stream[objectStart] == '\t'))
            ++objectStart;
        if (objectStart == stream.size())
            break;

        const auto separator = stream.find(';', objectStart);
        const std::size_t objectEnd = separator == std::string_view::npos
            ? stream.size() : separator;
        auto record = stream.substr(objectStart, objectEnd - objectStart);
        GdLevelObject object;
        std::size_t cursor = 0;

        while (cursor < record.size()) {
            const auto keyEnd = record.find(',', cursor);
            if (keyEnd == std::string_view::npos) {
                result.error = "missing value for property key";
                result.errorOffset = objectStart + cursor;
                return result;
            }
            auto keyText = trim(record.substr(cursor, keyEnd - cursor));
            int key{};
            const auto keyParse = std::from_chars(keyText.data(), keyText.data() + keyText.size(), key);
            if (keyText.empty() || keyParse.ec != std::errc{} ||
                keyParse.ptr != keyText.data() + keyText.size() || key < 0) {
                result.error = "invalid numeric property key";
                result.errorOffset = objectStart + cursor;
                return result;
            }

            cursor = keyEnd + 1;
            const auto valueEnd = record.find(',', cursor);
            auto valueText = trim(record.substr(cursor,
                valueEnd == std::string_view::npos ? record.size() - cursor : valueEnd - cursor));
            if (valueText.empty()) {
                result.error = "empty property value";
                result.errorOffset = objectStart + cursor;
                return result;
            }
            // Keep the last occurrence, matching the effective value when a
            // serialized object repeats a property while preserving all keys.
            object.properties[key] = std::string(valueText);
            cursor = valueEnd == std::string_view::npos ? record.size() : valueEnd + 1;
        }

        if (!object.properties.empty())
            result.objects.push_back(std::move(object));
        objectStart = separator == std::string_view::npos ? stream.size() : separator + 1;
    }
    return result;
}

} // namespace falkana::gameplay
