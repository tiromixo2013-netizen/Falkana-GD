#pragma once

namespace falkana::gameplay {

// Exact state writes from PlayerObject::stopRotation(bool), GD 2.2081
// Android ARM64, ELF 0x00622ecc (Ghidra VA 0x00722ecc, 20 bytes).
// The native routine ignores its boolean argument and clears these four
// fields. This typed state is deliberately separate from raw object memory.
struct Gd22StopRotationState {
    bool rotationActive708{false}; // PlayerObject +0x708
    bool rotationActive709{false}; // PlayerObject +0x709
    bool rotationActive658{false}; // PlayerObject +0x658
    float rotationSpeed700{0.0f};  // PlayerObject +0x700
};

class Gd22StopRotation final {
public:
    static void apply(Gd22StopRotationState& state) noexcept {
        state.rotationActive708 = false;
        state.rotationActive709 = false;
        state.rotationActive658 = false;
        state.rotationSpeed700 = 0.0f;
    }
};

} // namespace falkana::gameplay
