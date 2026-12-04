#include "GdLevelCodec.h"

#include <array>
#include <cstdint>
#include <vector>
#include <zlib.h>

namespace falkana::gameplay {
namespace {

int base64Value(unsigned char c) noexcept {
    if (c >= 'A' && c <= 'Z') return c - 'A';
    if (c >= 'a' && c <= 'z') return c - 'a' + 26;
    if (c >= '0' && c <= '9') return c - '0' + 52;
    if (c == '-' || c == '+') return 62;
    if (c == '_' || c == '/') return 63;
    return -1;
}

bool decodeBase64(std::string_view input, std::vector<std::uint8_t>& output,
                  std::string& error) {
    std::uint32_t accumulator = 0;
    int bitCount = 0;
    bool paddingStarted = false;
    int paddingCount = 0;

    for (unsigned char c : input) {
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n')
            continue;
        if (c == '=') {
            paddingStarted = true;
            ++paddingCount;
            if (paddingCount > 2) {
                error = "invalid Base64 padding";
                return false;
            }
            continue;
        }
        if (paddingStarted) {
            error = "Base64 data found after padding";
            return false;
        }

        const int value = base64Value(c);
        if (value < 0) {
            error = "invalid Base64 character";
            return false;
        }

        accumulator = (accumulator << 6u) | static_cast<std::uint32_t>(value);
        bitCount += 6;
        if (bitCount >= 8) {
            bitCount -= 8;
            output.push_back(static_cast<std::uint8_t>((accumulator >> bitCount) & 0xffu));
        }
    }

    if (bitCount == 6 || (bitCount != 0 && bitCount != 2 && bitCount != 4)) {
        error = "invalid Base64 length";
        return false;
    }
    if (bitCount != 0) {
        const auto mask = (1u << bitCount) - 1u;
        if ((accumulator & mask) != 0u) {
            error = "non-zero trailing Base64 bits";
            return false;
        }
    }
    if ((paddingCount == 1 && bitCount != 2) ||
        (paddingCount == 2 && bitCount != 4)) {
        error = "inconsistent Base64 padding";
        return false;
    }
    return !output.empty();
}

bool inflateGzip(const std::vector<std::uint8_t>& compressed,
                 std::size_t maxOutputBytes, std::string& output,
                 std::string& error) {
    z_stream stream{};
    if (inflateInit2(&stream, MAX_WBITS + 32) != Z_OK) {
        error = "zlib inflate initialization failed";
        return false;
    }

    stream.next_in = const_cast<Bytef*>(
        reinterpret_cast<const Bytef*>(compressed.data()));
    stream.avail_in = static_cast<uInt>(compressed.size());

    std::array<unsigned char, 16 * 1024> chunk{};
    int status = Z_OK;
    while (status == Z_OK) {
        stream.next_out = chunk.data();
        stream.avail_out = static_cast<uInt>(chunk.size());
        status = inflate(&stream, Z_NO_FLUSH);

        const auto produced = chunk.size() - stream.avail_out;
        if (produced > maxOutputBytes - output.size()) {
            error = "decompressed level exceeds configured size limit";
            inflateEnd(&stream);
            return false;
        }
        output.append(reinterpret_cast<const char*>(chunk.data()), produced);
    }

    inflateEnd(&stream);
    if (status != Z_STREAM_END) {
        error = "invalid or truncated gzip level payload";
        return false;
    }
    return true;
}

} // namespace

GdLevelDecodeResult GdLevelCodec::decode(std::string_view encoded,
                                         std::size_t maxOutputBytes) {
    GdLevelDecodeResult result;
    if (encoded.empty()) {
        result.error = "empty encoded level";
        return result;
    }
    if (maxOutputBytes == 0) {
        result.error = "decompression size limit must be positive";
        return result;
    }

    std::vector<std::uint8_t> compressed;
    compressed.reserve(encoded.size() * 3 / 4);
    if (!decodeBase64(encoded, compressed, result.error))
        return result;

    if (!inflateGzip(compressed, maxOutputBytes, result.decoded, result.error))
        result.decoded.clear();
    return result;
}

} // namespace falkana::gameplay
