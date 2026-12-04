#include "GdLevelObjectStream.h"

#include <cassert>
#include <cmath>

using namespace falkana::gameplay;

int main() {
    const auto parsed = GdLevelObjectStream::parse(
        "1,1,2,125.5,3,-42,6,90,999,opaque;1,8,2,200,3,10,35,1;;");
    assert(parsed);
    assert(parsed.objects.size() == 2);

    const auto& first = parsed.objects[0];
    assert(first.objectId() == 1);
    assert(first.x() && std::abs(*first.x() - 125.5) < 1e-9);
    assert(first.y() && std::abs(*first.y() + 42.0) < 1e-9);
    assert(first.integer(6) == 90);
    assert(first.value(999) && *first.value(999) == "opaque");

    const auto& second = parsed.objects[1];
    assert(second.objectId() == 8);
    assert(second.x() == 200.0);

    const auto malformed = GdLevelObjectStream::parse("1,1,2");
    assert(!malformed);
    assert(malformed.errorOffset == 0);

    const auto invalidKey = GdLevelObjectStream::parse("x,1");
    assert(!invalidKey);

    const auto nonFinite = GdLevelObjectStream::parse("1,1,2,nan");
    assert(nonFinite);
    assert(!nonFinite.objects[0].x());
    return 0;
}
