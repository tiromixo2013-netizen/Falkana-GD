#include "Gd22CountdownState.h"

#include <cassert>
#include <cstdint>
#include <limits>

int main() {
    using falkana::gameplay::Gd22CountdownFields;
    using falkana::gameplay::decrementGd22CountdownFields;
    using falkana::gameplay::resetGd22CountdownFields;

    static_assert(Gd22CountdownFields::offsets.size() == 10);
    Gd22CountdownFields fields{};
    fields.values = {9, 8, 7, 6, 5, 4, 3, 2, 1, 0};

    decrementGd22CountdownFields(fields);
    assert((fields.values == std::array<std::uint32_t, 10>{8, 7, 6, 5, 4, 3, 2, 1, 0,
        std::numeric_limits<std::uint32_t>::max()}));

    // The original instruction sequence has no zero clamp.
    fields.values.fill(0);
    decrementGd22CountdownFields(fields);
    for (const auto value : fields.values) {
        assert(value == std::numeric_limits<std::uint32_t>::max());
    }

    resetGd22CountdownFields(fields);
    for (const auto value : fields.values) {
        assert(value == 0);
    }
    return 0;
}
