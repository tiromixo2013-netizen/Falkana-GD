#include "falkana/gameplay/object_record_parser.hpp"

#include <cassert>
#include <string>

using namespace falkana::gameplay;

int main() {
    {
        const auto parsed = parseObjectRecord("1,915,2,120.5,3,-44,103,1");
        assert(parsed.assignedFieldCount == 4);
        assert(parsed.ignoredFieldCount == 0);
        assert(!parsed.finalTokenConsumedAsValue);
        assert(parsed.fields.has(1));
        assert(*parsed.fields.get(1) == "915");
        assert(*parsed.fields.get(2) == "120.5");
        assert(*parsed.fields.get(3) == "-44");
        assert(*parsed.fields.get(103) == "1");
        assert(!parsed.fields.has(0));
        assert(!parsed.fields.has(601));
    }

    {
        const auto parsed = parseObjectRecord(
            "1,first,2,,1,last,0,ignored,601,ignored,3,valid,4");
        assert(parsed.assignedFieldCount == 4);
        assert(parsed.ignoredFieldCount == 2);
        assert(*parsed.fields.get(1) == "last");
        assert(parsed.fields.has(2));
        assert(parsed.fields.get(2)->empty());
        assert(*parsed.fields.get(3) == "valid");
        assert(!parsed.finalTokenConsumedAsValue);
        assert(*parsed.fields.get(4) == "4");
        assert(!parsed.fields.has(0));
        assert(!parsed.fields.has(601));
    }

    {
        // The original uses atoi-like prefix conversion for field IDs.
        const auto parsed = parseObjectRecord("12suffix,value,13,tail");
        assert(parsed.fields.has(12));
        assert(*parsed.fields.get(12) == "value");
        assert(*parsed.fields.get(13) == "tail");
    }

    {
        const auto parsed = parseObjectRecord("not-a-key,value");
        assert(parsed.assignedFieldCount == 0);
        assert(parsed.ignoredFieldCount == 1);
    }

    {
        const auto parsed = parseObjectRecord("1");
        assert(parsed.assignedFieldCount == 1);
        assert(parsed.finalTokenConsumedAsValue);
        assert(*parsed.fields.get(1) == "1");
    }

    {
        const auto parsed = parseObjectRecord("");
        assert(parsed.assignedFieldCount == 0);
        assert(!parsed.finalTokenConsumedAsValue);
    }
}
