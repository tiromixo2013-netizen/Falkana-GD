#pragma once

#include <array>
#include <cstdint>

namespace falkana::gameplay {

// Typed storage for the six 32-bit values touched by the native routine.
// Names intentionally retain raw slot identifiers: their wider gameplay
// semantics have not been independently established.
struct Gd22CollisionLogSlots {
    std::int32_t slot5b8{-1};
    std::int32_t slot5bc{-1};
    std::int32_t slot5c0{-1};
    std::int32_t slot5c4{-1};
    std::int32_t slot5c8{-1};
    std::int32_t slot5cc{-1};
};

class Gd22ResetCollisionLog final {
public:
    // Exact PlayerObject::resetCollisionLog(bool), ELF VA 0x00622ef8.
    // The original clears four CCDictionaries before updating these slots.
    template <typename Dictionary>
    static void apply(const std::array<Dictionary*, 4>& dictionaries,
                      Gd22CollisionLogSlots& slots,
                      bool resetHistory) {
        for (Dictionary* dictionary : dictionaries)
            dictionary->removeAllObjects();

        if (resetHistory) {
            slots.slot5cc = -1;
            slots.slot5c8 = -1;
        } else {
            slots.slot5cc = slots.slot5bc;
            slots.slot5c8 = slots.slot5b8;
        }

        slots.slot5b8 = -1;
        slots.slot5bc = -1;
        slots.slot5c0 = -1;
        slots.slot5c4 = -1;
    }
};

} // namespace falkana::gameplay
