#include "Gd22SlopeClassification.h"

#include <cstdint>

int main() {
    using falkana::gameplay::Gd22SlopeClassification;

    struct Expected {
        std::uint32_t kind;
        bool wallLeft;
        bool floorTop;
    };

    constexpr Expected cases[] = {
        {0u, false, false},
        {1u, false, true},
        {2u, true, false},
        {3u, true, true},
        {4u, true, false},
        {5u, false, true},
        {6u, true, true},
        {7u, false, false},
        {8u, false, false},
        {0xffffffffu, false, false},
    };

    for (const auto& item : cases) {
        if (Gd22SlopeClassification::wallLeft(item.kind) != item.wallLeft)
            return 1;
        if (Gd22SlopeClassification::floorTop(item.kind) != item.floorTop)
            return 2;
    }

    // The classifications are independent; 3 and 6 satisfy both.
    if (!Gd22SlopeClassification::wallLeft(3u) ||
        !Gd22SlopeClassification::floorTop(3u) ||
        !Gd22SlopeClassification::wallLeft(6u) ||
        !Gd22SlopeClassification::floorTop(6u))
        return 3;

    return 0;
}
