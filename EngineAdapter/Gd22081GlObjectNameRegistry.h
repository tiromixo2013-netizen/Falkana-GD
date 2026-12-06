#pragma once

// Binary-facing OpenGL ES object-name bookkeeping for Geometry Dash 2.2081.
// This is deliberately API-neutral: it allocates/validates numeric names only.
// Vulkan resources are created later by the Falkana command executor.
#include <array>
#include <cstddef>
#include <cstdint>
#include <mutex>
#include <unordered_set>
#include <vector>

namespace falkana::gd22081 {

enum class GlObjectNamespace : std::uint8_t {
    Buffer,
    Texture,
    Framebuffer,
    Renderbuffer,
    Shader,
    Program,
    Count
};

class GlObjectNameRegistry final {
public:
    using Name = std::uint32_t;

    bool generate(GlObjectNamespace space, std::size_t count, std::vector<Name>& out) {
        out.clear();
        const auto index = toIndex(space);
        if (index >= spaces_.size())
            return false;
        if (count == 0)
            return true;

        std::lock_guard<std::mutex> lock(mutex_);
        auto& names = spaces_[index];
        std::vector<Name> generated;
        generated.reserve(count);
        Name candidate = next_[index];

        // Keep generation atomic: on exhaustion, publish no partial name list.
        for (std::size_t i = 0; i < count; ++i) {
            std::size_t probes = 0;
            while (candidate == 0 || names.find(candidate) != names.end()) {
                ++candidate;
                if (candidate == 0)
                    candidate = 1;
                if (++probes > names.size())
                    return false;
            }
            generated.push_back(candidate);
            ++candidate;
            if (candidate == 0)
                candidate = 1;
        }

        for (const auto name : generated)
            names.insert(name);
        next_[index] = candidate;
        out.swap(generated);
        return true;
    }

    bool reserve(GlObjectNamespace space, Name name) {
        const auto index = toIndex(space);
        if (index >= spaces_.size() || name == 0)
            return false;
        std::lock_guard<std::mutex> lock(mutex_);
        const bool inserted = spaces_[index].insert(name).second;
        if (inserted && name >= next_[index]) {
            next_[index] = name + 1;
            if (next_[index] == 0)
                next_[index] = 1;
        }
        return inserted;
    }

    bool erase(GlObjectNamespace space, Name name) {
        const auto index = toIndex(space);
        if (index >= spaces_.size() || name == 0)
            return false;
        std::lock_guard<std::mutex> lock(mutex_);
        return spaces_[index].erase(name) != 0;
    }

    bool contains(GlObjectNamespace space, Name name) const {
        const auto index = toIndex(space);
        if (index >= spaces_.size() || name == 0)
            return false;
        std::lock_guard<std::mutex> lock(mutex_);
        return spaces_[index].find(name) != spaces_[index].end();
    }

    std::size_t count(GlObjectNamespace space) const {
        const auto index = toIndex(space);
        if (index >= spaces_.size())
            return 0;
        std::lock_guard<std::mutex> lock(mutex_);
        return spaces_[index].size();
    }

    void clear() {
        std::lock_guard<std::mutex> lock(mutex_);
        for (auto& names : spaces_)
            names.clear();
        next_.fill(1);
    }

private:
    static constexpr std::size_t toIndex(GlObjectNamespace space) {
        return static_cast<std::size_t>(space);
    }

    mutable std::mutex mutex_;
    std::array<std::unordered_set<Name>, static_cast<std::size_t>(GlObjectNamespace::Count)> spaces_{};
    std::array<Name, static_cast<std::size_t>(GlObjectNamespace::Count)> next_{{1, 1, 1, 1, 1, 1}};
};

} // namespace falkana::gd22081
