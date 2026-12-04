#include "GdLevelDocument.h"

#include <string_view>

namespace falkana::gameplay {
namespace {

std::string_view trim(std::string_view value) noexcept {
    while (!value.empty() &&
           (value.front() == ' ' || value.front() == '\t' ||
            value.front() == '\r' || value.front() == '\n'))
        value.remove_prefix(1);
    while (!value.empty() &&
           (value.back() == ' ' || value.back() == '\t' ||
            value.back() == '\r' || value.back() == '\n'))
        value.remove_suffix(1);
    return value;
}

bool parseMetadata(std::string_view header, GdLevelDocument& document,
                   std::string& error) {
    std::size_t cursor = 0;
    while (cursor < header.size()) {
        const auto keyEnd = header.find(',', cursor);
        if (keyEnd == std::string_view::npos) {
            error = "metadata key has no value";
            return false;
        }
        const auto key = trim(header.substr(cursor, keyEnd - cursor));
        cursor = keyEnd + 1;

        const auto valueEnd = header.find(',', cursor);
        const auto value = trim(header.substr(
            cursor, valueEnd == std::string_view::npos
                ? header.size() - cursor : valueEnd - cursor));

        if (key.empty()) {
            error = "empty metadata key";
            return false;
        }
        document.metadata[std::string(key)] = std::string(value);
        cursor = valueEnd == std::string_view::npos ? header.size() : valueEnd + 1;
    }
    return true;
}

} // namespace

GdLevelDocumentParseResult GdLevelDocumentParser::parseDecoded(
    std::string_view decodedStream) {
    GdLevelDocumentParseResult result;
    if (decodedStream.empty()) {
        result.error = "empty decoded level stream";
        return result;
    }

    const auto separator = decodedStream.find(';');
    if (separator == std::string_view::npos) {
        result.error = "level stream has no metadata/object separator";
        return result;
    }

    const auto header = trim(decodedStream.substr(0, separator));
    if (!parseMetadata(header, result.document, result.error)) {
        result.errorOffset = 0;
        return result;
    }

    const auto objectStream = decodedStream.substr(separator + 1);
    auto objects = GdLevelObjectStream::parse(objectStream);
    if (!objects) {
        result.error = objects.error;
        result.errorOffset = separator + 1 + objects.errorOffset;
        return result;
    }

    result.document.objects = std::move(objects.objects);
    return result;
}

} // namespace falkana::gameplay
