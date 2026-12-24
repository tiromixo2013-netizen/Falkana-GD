#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <vector>
#include <utility>

namespace falkana::gd22081 {

class Gd22081GlesVertexFormat final {
public:
    static bool decodeScalar(const void* source, std::uint32_t type,
                             bool normalized, float& value) noexcept {
        if (!source) return false;
        switch (type) {
        case 0x1406: std::memcpy(&value, source, sizeof(float)); return true;
        case 0x1400: {
            std::int8_t v{}; std::memcpy(&v, source, sizeof(v));
            value = normalized ? (std::max)(-1.f, static_cast<float>(v) / 127.f)
                               : static_cast<float>(v); return true;
        }
        case 0x1401: {
            std::uint8_t v{}; std::memcpy(&v, source, sizeof(v));
            value = normalized ? static_cast<float>(v) / 255.f : static_cast<float>(v); return true;
        }
        case 0x1402: {
            std::int16_t v{}; std::memcpy(&v, source, sizeof(v));
            value = normalized ? (std::max)(-1.f, static_cast<float>(v) / 32767.f)
                               : static_cast<float>(v); return true;
        }
        case 0x1403: {
            std::uint16_t v{}; std::memcpy(&v, source, sizeof(v));
            value = normalized ? static_cast<float>(v) / 65535.f : static_cast<float>(v); return true;
        }
        case 0x140C: {
            std::int32_t v{}; std::memcpy(&v, source, sizeof(v));
            value = static_cast<float>(v) / 65536.f; return true;
        }
        default: return false;
        }
    }
};

class Gd22081GlesIndexFormat final {
public:
    static bool decode(const std::byte* source, std::size_t sourceSize,
                       std::uint32_t type, std::size_t count, bool triangleFan,
                       std::vector<std::uint32_t>& output,
                       std::uint32_t& maxIndex) {
        const std::size_t scalarBytes = type == 0x1401 ? 1u : type == 0x1403 ? 2u : 0u;
        if (!scalarBytes || (count > 0 && !source) || count > sourceSize / scalarBytes)
            return false;
        std::vector<std::uint32_t> input;
        try { input.reserve(count); } catch (...) { return false; }
        maxIndex = 0;
        for (std::size_t i = 0; i < count; ++i) {
            std::uint32_t value = 0;
            if (scalarBytes == 1) value = std::to_integer<std::uint8_t>(source[i]);
            else {
                std::uint16_t shortValue{};
                std::memcpy(&shortValue, source + i * sizeof(shortValue), sizeof(shortValue));
                value = shortValue;
            }
            input.push_back(value);
            maxIndex = (std::max)(maxIndex, value);
        }
        try {
            output.clear();
            if (triangleFan) {
                if (count >= 3) {
                    output.reserve((count - 2) * 3);
                    for (std::size_t i = 1; i + 1 < count; ++i) {
                        output.push_back(input[0]);
                        output.push_back(input[i]);
                        output.push_back(input[i + 1]);
                    }
                }
            } else output = std::move(input);
        } catch (...) { return false; }
        return true;
    }
};

} // namespace falkana::gd22081
