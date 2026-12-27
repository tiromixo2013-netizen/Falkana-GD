#include "falkana/gameplay/hsv_from_string.hpp"

#include <cassert>
#include <cmath>

using namespace falkana::gameplay;

int main() {
    static_assert(kHSVStringDelimiter == "a");

    {
        const auto value = parseHSVFromString("");
        assert(isDefaultHSVFromStringResult(value));
    }

    {
        // Fewer than five split entries returns the zero-initialized default.
        assert(isDefaultHSVFromStringResult(parseHSVFromString("1a2a3a1")));
        assert(isDefaultHSVFromStringResult(parseHSVFromString("1a2a3a1a")));
    }

    {
        const auto value = parseHSVFromString("0.25a0.5a0.75a1a0");
        assert(value.component0 == 0.25f);
        assert(value.component1 == 0.5f);
        assert(value.component2 == 0.75f);
        assert(value.flag0);
        assert(!value.flag1);
        assert(!isDefaultHSVFromStringResult(value));
    }

    {
        // atof/atoi-compatible prefix parsing is retained.
        const auto value = parseHSVFromString("2.5xyza-3.25xyza4.75xyza-1xyza9xyz");
        assert(value.component0 == 2.5f);
        assert(value.component1 == -3.25f);
        assert(value.component2 == 4.75f);
        assert(value.flag0);
        assert(value.flag1);
    }

    {
        // Consecutive delimiters produce interior empty tokens.
        const auto value = parseHSVFromString("1aa3a1a1");
        assert(value.component0 == 1.0f);
        assert(value.component1 == 0.0f);
        assert(value.component2 == 3.0f);
        assert(value.flag0 && value.flag1);
    }

    {
        // A final empty token after a trailing delimiter is not appended.
        assert(isDefaultHSVFromStringResult(parseHSVFromString("1a2a3a1a")));
    }

    {
        // Empty tokens in the middle count toward the five-token threshold.
        const auto value = parseHSVFromString("a1a2a0a1");
        assert(value.component0 == 0.0f);
        assert(value.component1 == 1.0f);
        assert(value.component2 == 2.0f);
        assert(!value.flag0 && value.flag1);
    }

    {
        const auto value = parseHSVFromString("NANa0a0a0a0");
        assert(std::isnan(value.component0));
        assert(!isDefaultHSVFromStringResult(value));
    }
}
