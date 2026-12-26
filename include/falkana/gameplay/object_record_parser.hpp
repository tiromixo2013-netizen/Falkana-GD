#pragma once

#include <array>
#include <cstddef>
#include <string>
#include <string_view>

namespace falkana::gameplay {

// Geometry Dash 2.2081 object records use comma-separated key/value pairs.
// The original GameObject::objectFromVector consumes a 601-slot indexed
// string table and a parallel presence table; slot zero is unused here.
inline constexpr std::size_t kObjectRecordFieldCount = 601;
inline constexpr int kObjectRecordMinFieldId = 1;
inline constexpr int kObjectRecordMaxFieldId = 600;

struct ObjectRecordFields {
    std::array<std::string, kObjectRecordFieldCount> values{};
    std::array<bool, kObjectRecordFieldCount> present{};

    [[nodiscard]] bool has(int fieldId) const noexcept;
    [[nodiscard]] const std::string* get(int fieldId) const noexcept;
};

struct ObjectRecordParseResult {
    ObjectRecordFields fields{};
    std::size_t assignedFieldCount{};
    std::size_t ignoredFieldCount{};
    bool finalTokenConsumedAsValue{};
};

// Mirrors the original record tokenizer's alternating key,value scan.
// Numeric keys follow atoi-style prefix parsing; only IDs 1..600 are stored.
// Duplicate IDs overwrite earlier values, including with an empty value.
[[nodiscard]] ObjectRecordParseResult parseObjectRecord(std::string_view record);

} // namespace falkana::gameplay
