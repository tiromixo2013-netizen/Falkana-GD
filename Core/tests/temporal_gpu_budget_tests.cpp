#include "TemporalGpuBudget.h"

int main() {
    using falkana::renderdata::TemporalGpuBudget;
    using falkana::renderdata::TemporalGpuExtent;

    constexpr std::size_t budget = 12u * 1024u * 1024u;
    TemporalGpuExtent extent{};

    if (!TemporalGpuBudget::fit(1080, 2400, 4, budget, extent)) return 1;
    if (extent.width <= 0 || extent.height <= 0) return 2;
    if (extent.width > 1080 || extent.height > 2400) return 3;
    if (extent.nominalBytes > budget) return 4;
    if (extent.width * extent.height > static_cast<int>(budget / 16u)) return 5;

    if (!TemporalGpuBudget::fit(640, 360, 4, budget, extent)) return 6;
    if (extent.width != 640 || extent.height != 360 ||
        extent.nominalBytes != 640u * 360u * 16u) return 7;

    if (TemporalGpuBudget::fit(0, 360, 4, budget, extent)) return 8;
    if (TemporalGpuBudget::fit(640, 360, 0, budget, extent)) return 9;
    if (TemporalGpuBudget::fit(640, 360, 4, 15u, extent)) return 10;

    if (!TemporalGpuBudget::fit(4000, 3000, 4, 1024u, extent)) return 11;
    if (extent.nominalBytes > 1024u || extent.width <= 0 || extent.height <= 0) return 12;
    return 0;
}
