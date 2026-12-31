#include "Gd22RealPositionOrder.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <iostream>

int main() {
    using falkana::gameplay::gd22RealPositionSortKey;
    using falkana::gameplay::gd22RealPositionXLess;

    // ARM64 FCVTZS truncates toward zero, not floor.
    if (gd22RealPositionSortKey(12.99f) != 12) return 1;
    if (gd22RealPositionSortKey(-12.99f) != -12) return 2;
    if (gd22RealPositionSortKey(-0.99f) != 0) return 3;

    // Original comparator places positions in the same integer bucket equal.
    if (gd22RealPositionXLess(12.1f, 12.9f)) return 4;
    if (gd22RealPositionXLess(-12.9f, -12.1f)) return 5;
    if (!gd22RealPositionXLess(12.99f, 13.0f)) return 6;
    if (!gd22RealPositionXLess(-13.0f, -12.99f)) return 7;

    // std::sort replacement uses key comparison rather than signed subtraction,
    // avoiding C++ signed-overflow UB while preserving order for valid keys.
    std::array<float, 7> xs{3.8f, -1.9f, 2.2f, -1.1f, 0.9f, 2.8f, -3.4f};
    std::sort(xs.begin(), xs.end(), gd22RealPositionXLess);
    const std::array<std::int32_t, 7> expected{-3, -1, -1, 0, 2, 2, 3};
    for (std::size_t i = 0; i < xs.size(); ++i) {
        if (gd22RealPositionSortKey(xs[i]) != expected[i]) {
            std::cerr << "xCompRealPos ordering mismatch at " << i << '\n';
            return 8;
        }
    }
    return 0;
}
