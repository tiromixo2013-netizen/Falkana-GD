#pragma once

#include <cstddef>
#include <string>
#include <string_view>

namespace falkana::gameplay {

struct GdLevelDecodeResult {
    std::string decoded;
    std::string error;
    explicit operator bool() const noexcept { return error.empty(); }
};

class GdLevelCodec final {
public:
    // GD 2.2 level payloads are URL-safe Base64 containing a gzip stream.
    static GdLevelDecodeResult decode(std::string_view encoded,
                                     std::size_t maxOutputBytes = 64u * 1024u * 1024u);
};

} // namespace falkana::gameplay
