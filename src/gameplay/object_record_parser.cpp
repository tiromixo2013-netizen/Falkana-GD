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
        if (keyEnd == std::string_view::npos) {
            result.trailingKeyWithoutValue = true;
            break;
        }

        const std::string keyText(record.substr(cursor, keyEnd - cursor));
        const int fieldId = std::atoi(keyText.c_str());
        cursor = keyEnd + 1;

        const auto valueEnd = record.find(',', cursor);
        const auto value = record.substr(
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

        if (valueEnd == std::string_view::npos) {
            break;
        }
        cursor = valueEnd + 1;
    }

    return result;
}

} // namespace falkana::gameplay
