#pragma once

#include <cstddef>
#include <cstdint>
#include <mutex>
#include <optional>
#include <unordered_map>

namespace falkana::compat {

// Runtime identity bridge only. It never casts, owns, retains, or deletes either
// pointer. Original Cocos objects and Axmol nodes keep their own lifetimes.
class CocosNodeBindingRegistry final {
public:
    enum class Ownership : std::uint8_t {
        Borrowed,
        AdapterOwned
    };

    struct Handle {
        const void* original{};
        void* axmol{};
        std::uint64_t generation{};
        Ownership ownership{Ownership::Borrowed};
    };

    bool bind(const void* original, void* axmol, Ownership ownership) {
        if (!original || !axmol) return false;
        std::lock_guard<std::mutex> lock(mutex_);
        if (byOriginal_.find(original) != byOriginal_.end() || byAxmol_.find(axmol) != byAxmol_.end()) return false;
        Handle h{original, axmol, ++generation_, ownership};
        byOriginal_.emplace(original, h);
        byAxmol_.emplace(axmol, original);
        return true;
    }

    std::optional<Handle> findOriginal(const void* original) const {
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = byOriginal_.find(original);
        if (it == byOriginal_.end()) return std::nullopt;
        return it->second;
    }

    std::optional<Handle> findAxmol(const void* axmol) const {
        std::lock_guard<std::mutex> lock(mutex_);
        auto reverse = byAxmol_.find(const_cast<void*>(axmol));
        if (reverse == byAxmol_.end()) return std::nullopt;
        auto it = byOriginal_.find(reverse->second);
        if (it == byOriginal_.end()) return std::nullopt;
        return it->second;
    }

    // A copied handle becomes invalid as soon as its binding is removed,
    // even if the same original pointer is later rebound.
    void* resolve(const Handle& handle) const {
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = byOriginal_.find(handle.original);
        if (it == byOriginal_.end() || it->second.generation != handle.generation ||
            it->second.axmol != handle.axmol) return nullptr;
        return it->second.axmol;
    }

    bool unbindOriginal(const void* original) {
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = byOriginal_.find(original);
        if (it == byOriginal_.end()) return false;
        byAxmol_.erase(it->second.axmol);
        byOriginal_.erase(it);
        return true;
    }

    bool unbindAxmol(const void* axmol) {
        std::lock_guard<std::mutex> lock(mutex_);
        auto reverse = byAxmol_.find(const_cast<void*>(axmol));
        if (reverse == byAxmol_.end()) return false;
        byOriginal_.erase(reverse->second);
        byAxmol_.erase(reverse);
        return true;
    }

    std::size_t size() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return byOriginal_.size();
    }

private:
    mutable std::mutex mutex_;
    std::unordered_map<const void*, Handle> byOriginal_;
    std::unordered_map<void*, const void*> byAxmol_;
    std::uint64_t generation_{};
};

} // namespace falkana::compat
