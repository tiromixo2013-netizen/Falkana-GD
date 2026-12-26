#include "falkana/gameplay/object_record_parser.hpp"

#include <cstdlib>
#include <string>

namespace falkana::gameplay {

bool ObjectRecordFields::has(int fieldId) const noexcept {
    return fieldId >= kObjectRecordMinFieldId &&
           fieldId <= kObjectRecordMaxFieldId &&
           present[static_cast<std::size_t>(fieldId)];
}

const std::string* ObjectRecordFields::get(int fieldId) const noexcept {
    if (!has(fieldId))
        return nullptr;
    return &values[static_cast<std::size_t>(fieldId)];
}

ObjectRecordParseResult parseObjectRecord(std::string_view record) {
    ObjectRecordParseResult result;
    std::size_t cursor = 0;

    while (cursor < record.size()) {
        const auto keyEnd = record.find(',', cursor);
        const auto keyText = record.substr(
            cursor,
            keyEnd == std::string_view::npos
                ? std::string_view::npos
                : keyEnd - cursor);
        const std::string ownedKey(keyText);
        const int fieldId = std::atoi(ownedKey.c_str());

        // The original tokenizer toggles to the value phase even when no
        // comma follows the final key token. In that edge case it consumes
        // that same remaining token as the value instead of dropping it.
        if (keyEnd == std::string_view::npos)
            result.finalTokenConsumedAsValue = true;
        else
            cursor = keyEnd + 1;

        const auto valueEnd = keyEnd == std::string_view::npos
            ? std::string_view::npos
            : record.find(',', cursor);
        const auto value = keyEnd == std::string_view::npos
            ? keyText
            : record.substr(
                  cursor,
                  valueEnd == std::string_view::npos
                      ? std::string_view::npos
                      : valueEnd - cursor);

        if (fieldId >= kObjectRecordMinFieldId &&
            fieldId <= kObjectRecordMaxFieldId) {
            const auto index = static_cast<std::size_t>(fieldId);
            if (!result.fields.present[index])
                ++result.assignedFieldCount;
            result.fields.values[index].assign(value.data(), value.size());
            result.fields.present[index] = true;
        } else {
            ++result.ignoredFieldCount;
        }

        if (keyEnd == std::string_view::npos ||
            valueEnd == std::string_view::npos) {
            break;
        }
        cursor = valueEnd + 1;
    }

    return result;
}

} // namespace falkana::gameplay
