#include "Gd22081PlayerObjectStateMutator.h"

#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstring>

int main() {
    using namespace falkana::gd22081::abi;

    std::array<std::byte, 0x0a00> bytes{};
    const auto put = [&bytes](PlayerObjectField field, std::uint8_t value) {
        std::memcpy(bytes.data() + offsetOf(field), &value, sizeof(value));
    };
    const auto get = [&bytes](PlayerObjectField field) {
        std::uint8_t value = 0;
        std::memcpy(&value, bytes.data() + offsetOf(field), sizeof(value));
        return value;
    };

    MutableOriginalObjectBytes view{bytes.data(), bytes.size()};
    assert(PlayerObjectStateMutator::updateCheckpointMode(view, true));
    assert(get(PlayerObjectField::CheckpointMode) == 1);
    assert(PlayerObjectStateMutator::updateCheckpointMode(view, false));
    assert(get(PlayerObjectField::CheckpointMode) == 0);

    put(PlayerObjectField::JumpVariable95d, 1);
    put(PlayerObjectField::JumpVariable95e, 7);
    put(PlayerObjectField::JumpVariable961, 9);
    put(PlayerObjectField::JumpVariable962, 9);
    put(PlayerObjectField::JumpVariable963, 9);
    put(PlayerObjectField::JumpVariable964, 9);
    put(PlayerObjectField::JumpVariable965, 9);
    put(PlayerObjectField::JumpVariable966, 9);

    assert(PlayerObjectStateMutator::updateJumpVariables(view));
    assert(get(PlayerObjectField::JumpVariable961) == 1);
    assert(get(PlayerObjectField::JumpVariable962) == 7);
    assert(get(PlayerObjectField::JumpVariable963) == 0);
    assert(get(PlayerObjectField::JumpVariable964) == 0);
    assert(get(PlayerObjectField::JumpVariable965) == 0);
    assert(get(PlayerObjectField::JumpVariable966) == 0);

    // Validate-before-write: a truncated object is left byte-for-byte unchanged.
    std::array<std::byte, 0x965> truncated{};
    truncated.back() = std::byte{0x5a};
    const auto before = truncated;
    assert(!PlayerObjectStateMutator::updateJumpVariables(
        MutableOriginalObjectBytes{truncated.data(), truncated.size()}));
    assert(truncated == before);
    assert(!PlayerObjectStateMutator::updateCheckpointMode(
        MutableOriginalObjectBytes{nullptr, bytes.size()}, true));
    return 0;
}
