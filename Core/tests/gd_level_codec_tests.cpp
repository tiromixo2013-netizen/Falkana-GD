#include "GdLevelCodec.h"
#include "GdLevelDocument.h"

#include <cassert>
#include <string_view>

using namespace falkana::gameplay;

int main() {
    constexpr std::string_view encoded =
        "H4sIAAAAAAAC_x3KwQkAIRADwIby2F2N5-HrargCUoD9_w1CCCTM_utFqodKo9RUpLpCVGB_2eEeiJUwLGQj2u0HyYnp5Z9EhmM2rVhXcR0LQ7i4XwAAAA";

    const auto decoded = GdLevelCodec::decode(encoded);
    assert(decoded);
    assert(decoded.decoded ==
        "kS29,1_40_2_62_3_255_4_0_5_0,kA14,,kA6,0;"
        "1,29,2,135,3,135,7,158,8,3,9,255,10,10;"
        "1,8,2,525,3,15;");

    const auto parsed = GdLevelDocumentParser::parseDecoded(decoded.decoded);
    assert(parsed);
    assert(parsed.document.metadata.at("kS29") == "1_40_2_62_3_255_4_0_5_0");
    assert(parsed.document.metadata.at("kA14").empty());
    assert(parsed.document.metadata.at("kA6") == "0");
    assert(parsed.document.objects.size() == 2);
    assert(parsed.document.objects[0].objectId() == 29);
    assert(parsed.document.objects[0].x() == 135.0);
    assert(parsed.document.objects[0].y() == 135.0);
    assert(parsed.document.objects[1].objectId() == 8);
    assert(parsed.document.objects[1].x() == 525.0);

    const auto invalidBase64 = GdLevelCodec::decode("bad!");
    assert(!invalidBase64);

    const auto invalidGzip = GdLevelCodec::decode("AQID");
    assert(!invalidGzip);

    const auto invalidHeader = GdLevelDocumentParser::parseDecoded("kS29,1_2_3");
    assert(!invalidHeader);
    return 0;
}
