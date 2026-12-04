#include "GdLevelCodec.h"
#include "GdLevelDocument.h"

#include <cassert>
#include <string_view>

using namespace falkana::gameplay;

int main() {
    // A compressed excerpt from the real built-in level 1.txt in GD 2.2081.
    constexpr std::string_view encoded =
        "H4sIAAAAAAAC_32RSw7DMAgFL8QCsCG2uuoZcgAOkPvv-8BRWqmSN4-QGX9CrlMnSXQODddooWbRg8OC6TobAyaTmYz5lwlY6lr5t1T3uO1x32PbY9_jY4ff0qiKreKrdEKu56NSK5c7KnvlXD6vIsQvIQwZ48CtWyXOt0EDHd4bvgVjTg3jfjRPbTrl1vhF42sNSKYlWS7KveeRvd9UmB9cfR93_wGaG9SJ8AEAAA";

    const auto decoded = GdLevelCodec::decode(encoded);
    assert(decoded);
    assert(decoded.decoded.find("kS29,1_40_2_62_3_255_4_0_5_0") == 0);

    const auto parsed = GdLevelDocumentParser::parseDecoded(decoded.decoded);
    assert(parsed);
    assert(parsed.document.metadata.at("kS29") == "1_40_2_62_3_255_4_0_5_0");
    assert(parsed.document.metadata.at("kS30") == "1_0_2_19_3_200_4_0_5_0");
    assert(parsed.document.metadata.at("kA14").empty());
    assert(parsed.document.metadata.at("kA6") == "0");
    assert(parsed.document.objects.size() == 6);
    assert(parsed.document.objects[0].objectId() == 29);
    assert(parsed.document.objects[0].x() == 135.0);
    assert(parsed.document.objects[0].y() == 135.0);
    assert(parsed.document.objects[1].objectId() == 30);
    assert(parsed.document.objects[2].objectId() == 8);
    assert(parsed.document.objects[2].x() == 525.0);

    const auto invalidBase64 = GdLevelCodec::decode("bad!");
    assert(!invalidBase64);

    const auto invalidGzip = GdLevelCodec::decode("AQID");
    assert(!invalidGzip);

    const auto invalidHeader = GdLevelDocumentParser::parseDecoded("kS29,1_2_3");
    assert(!invalidHeader);
    return 0;
}
