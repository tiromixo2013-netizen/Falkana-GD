#pragma once

#include "Gd22081PlayerObjectFieldOffsets.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace falkana::gd22081::abi {

// Mutable counterpart to OriginalObjectBytes. The caller must establish the
// original PlayerObject identity and lifetime before constructing this view.
struct MutableOriginalObjectBytes final {
    std::byte* data{nullptr};
    std::size_t size{0};

    bool contains(PlayerObjectField field, std::size_t width) const noexcept {
        const auto offset = offsetOf(field);
        return data != nullptr && offset <= size && width <= size - offset;
    }
};

class PlayerObjectStateMutator final {
public:
    // Exact PlayerObject::updateCheckpointMode(bool) at VA 0x62e238:
    // store the argument byte at this + 0x5e5.
    static bool updateCheckpointMode(const MutableOriginalObjectBytes& bytes,
                                     bool enabled) noexcept {
        return writeByte(bytes, PlayerObjectField::CheckpointMode,
                         static_cast<std::uint8_t>(enabled));
    }

    // Exact PlayerObject::updateJumpVariables() at VA 0x62e528:
    // copy bytes 0x95d/0x95e to 0x961/0x962, then clear 0x963..0x966.
    // All ranges are validated before the first write, so a truncated object
    // is left untouched.
    static bool updateJumpVariables(const MutableOriginalObjectBytes& bytes) noexcept {
        constexpr PlayerObjectField fields[] = {
            PlayerObjectField::JumpVariable95d,
            PlayerObjectField::JumpVariable95e,
            PlayerObjectField::JumpVariable961,
            PlayerObjectField::JumpVariable962,
            PlayerObjectField::JumpVariable963,
            PlayerObjectField::JumpVariable964,
            PlayerObjectField::JumpVariable965,
            PlayerObjectField::JumpVariable966
        };
        for (const auto field : fields) {
            if (!bytes.contains(field, sizeof(std::uint8_t)))
                return false;
        }

        const auto source95d = readByte(bytes, PlayerObjectField::JumpVariable95d);
        const auto source95e = readByte(bytes, PlayerObjectField::JumpVariable95e);
        writeByteUnchecked(bytes, PlayerObjectField::JumpVariable961, source95d);
        writeByteUnchecked(bytes, PlayerObjectField::JumpVariable962, source95e);
        writeByteUnchecked(bytes, PlayerObjectField::JumpVariable963, 0);
        writeByteUnchecked(bytes, PlayerObjectField::JumpVariable964, 0);
        writeByteUnchecked(bytes, PlayerObjectField::JumpVariable965, 0);
        writeByteUnchecked(bytes, PlayerObjectField::JumpVariable966, 0);
        return true;
    }

private:
    static std::uint8_t readByte(const MutableOriginalObjectBytes& bytes,
                                 PlayerObjectField field) noexcept {
        std::uint8_t value = 0;
        std::memcpy(&value, bytes.data + offsetOf(field), sizeof(value));
        return value;
    }

    static void writeByteUnchecked(const MutableOriginalObjectBytes& bytes,
                                   PlayerObjectField field,
                                   std::uint8_t value) noexcept {
        std::memcpy(bytes.data + offsetOf(field), &value, sizeof(value));
    }

    static bool writeByte(const MutableOriginalObjectBytes& bytes,
                          PlayerObjectField field,
                          std::uint8_t value) noexcept {
        if (!bytes.contains(field, sizeof(value)))
            return false;
        writeByteUnchecked(bytes, field, value);
        return true;
    }
};

} // namespace falkana::gd22081::abi
