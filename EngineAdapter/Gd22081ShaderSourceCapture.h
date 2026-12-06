#pragma once

// Bounded, thread-safe copy of the exact source fragments passed to
// glShaderSource. This is an observation layer only: it does not compile,
// rewrite, or claim to replace the original GLES call.
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

namespace falkana::gd22081 {

struct CapturedShaderSource {
    std::uint32_t shader{};
    std::vector<std::string> fragments;
    std::size_t byteCount{};
};

class Gd22081ShaderSourceCapture final {
public:
    static constexpr std::size_t kMaxFragments = 64;
    static constexpr std::size_t kMaxShaderBytes = 4u * 1024u * 1024u;

    // Mirrors glShaderSource's fragment/optional-length convention.
    // Returns false for invalid inputs or over-limit captures and leaves the
    // previous capture unchanged.
    bool capture(std::uint32_t shader, int count,
                 const char* const* strings, const int* lengths) {
        if (shader == 0 || count < 0 ||
            static_cast<std::size_t>(count) > kMaxFragments ||
            (count != 0 && strings == nullptr))
            return false;

        CapturedShaderSource next;
        next.shader = shader;
        next.fragments.reserve(static_cast<std::size_t>(count));

        for (int i = 0; i < count; ++i) {
            if (strings[i] == nullptr)
                return false;
            const std::size_t length = lengths != nullptr && lengths[i] >= 0
                ? static_cast<std::size_t>(lengths[i])
                : std::strlen(strings[i]);
            if (length > kMaxShaderBytes - next.byteCount)
                return false;
            next.fragments.emplace_back(strings[i], length);
            next.byteCount += length;
        }

        std::lock_guard<std::mutex> lock(mutex_);
        captures_[shader] = std::move(next);
        return true;
    }

    bool find(std::uint32_t shader, CapturedShaderSource& out) const {
        std::lock_guard<std::mutex> lock(mutex_);
        const auto it = captures_.find(shader);
        if (it == captures_.end())
            return false;
        out = it->second;
        return true;
    }

    void erase(std::uint32_t shader) {
        std::lock_guard<std::mutex> lock(mutex_);
        captures_.erase(shader);
    }

    void clear() {
        std::lock_guard<std::mutex> lock(mutex_);
        captures_.clear();
    }

private:
    mutable std::mutex mutex_;
    std::unordered_map<std::uint32_t, CapturedShaderSource> captures_;
};

} // namespace falkana::gd22081
