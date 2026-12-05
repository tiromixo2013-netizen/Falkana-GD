#pragma once

namespace falkana::gameplay {

// Exact four-double clear from PlayerObject::resetCollisionValues()
// (Geometry Dash 2.2081 Android ARM64 ELF 0x006232e4, 24 bytes).
// The original offsets are retained rather than guessing semantic names.
struct Gd22CollisionScalarValues {
    double offset930{0.0};
    double offset938{0.0};
    double offset940{0.0};
    double offset948{0.0};
};

inline void gd22ResetCollisionValues(Gd22CollisionScalarValues& values) noexcept {
    values.offset930 = 0.0;
    values.offset938 = 0.0;
    values.offset940 = 0.0;
    values.offset948 = 0.0;
}

} // namespace falkana::gameplay
