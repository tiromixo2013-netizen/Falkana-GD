#include "Ktx2BasisTranscoder.h"

#include <array>
#include <cstdint>
#include <string>

using namespace falkana::engine;

int main() {
    Ktx2TranscodedImage output;
    std::string error;

    if (Ktx2BasisTranscoder::transcode({}, TextureFormat::RGBA8, output, &error))
        return 1;
    if (error.empty())
        return 2;

    const std::array<std::uint8_t, 16> truncated{};
    if (Ktx2BasisTranscoder::transcode(truncated, TextureFormat::RGBA8, output, &error))
        return 3;

    if (Ktx2BasisTranscoder::kMaxDimension != 8192 ||
        Ktx2BasisTranscoder::kMaxOutputBytes != 64u * 1024u * 1024u)
        return 4;
    return 0;
}
