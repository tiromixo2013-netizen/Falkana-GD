#include "falkana/gameplay/hsv_from_string.hpp"

#include <array>
#include <cstdlib>
#include <string>

namespace falkana::gameplay {
namespace {

std::size_t splitLikeOriginal(
    std::string_view input,
    std::array<std::string_view, 5>& firstFive) noexcept {
    std::size_t count = 0;
    std::size_t start = 0;

    for (;;) {
        const auto found = input.find(kHSVStringDelimiter, start);
        const auto end = found == std::string_view::npos ? input.size() : found;

        // FUN_00683398 appends interior empty tokens, but suppresses the
        // final empty substring when a delimiter ends the input.
        if (start != input.size() || end != start) {
            if (count < firstFive.size())
                firstFive[count] = input.substr(start, end - start);
            ++count;
        }

        if (found == std::string_view::npos)
            break;
        start = found + kHSVStringDelimiter.size();
    }

    return count;
}

double atofLikeOriginal(std::string_view token) {
    const std::string owned(token);
    return std::atof(owned.c_str());
}

int atoiLikeOriginal(std::string_view token) {
    const std::string owned(token);
    return std::atoi(owned.c_str());
}

} // namespace

HSVFromStringResult parseHSVFromString(std::string_view serialized) noexcept {
    HSVFromStringResult result{};

    // The original routine skips splitting entirely for an empty string.
    if (serialized.empty())
        return result;

    std::array<std::string_view, 5> tokens{};
    if (splitLikeOriginal(serialized, tokens) < tokens.size())
        return result;

    result.component0 = static_cast<float>(atofLikeOriginal(tokens[0]));
    result.component1 = static_cast<float>(atofLikeOriginal(tokens[1]));
    result.component2 = static_cast<float>(atofLikeOriginal(tokens[2]));
    result.flag0 = atoiLikeOriginal(tokens[3]) != 0;
    result.flag1 = atoiLikeOriginal(tokens[4]) != 0;
    return result;
}

bool isDefaultHSVFromStringResult(
    const HSVFromStringResult& value) noexcept {
    // Both default aggregates observed in the ELF are in zero-initialized
    // .bss, so their load-time value is the all-zero 16-byte aggregate.
    return value.component0 == 0.0f &&
           value.component1 == 0.0f &&
           value.component2 == 0.0f &&
           !value.flag0 &&
           !value.flag1;
}

} // namespace falkana::gameplay
