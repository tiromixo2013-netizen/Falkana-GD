#pragma once

// Engine-independent port of GJEffectManager's two-integer triggered-ID
// registry. The original uses an ordered tree with lexicographic pair keys;
// std::set preserves the same key ordering and duplicate-suppression contract.
#include <cstddef>
#include <set>
#include <utility>

namespace falkana::gameplay {

class Gd22TriggeredIdRegistry final {
public:
    using Key = std::pair<int, int>;
    using Storage = std::set<Key>;

    bool contains(int first, int second) const {
        return entries_.find(Key{first, second}) != entries_.end();
    }

    // Returns true only when a new pair is inserted.
    bool insert(int first, int second) {
        return entries_.insert(Key{first, second}).second;
    }

    // Local container utility only; original manager removal semantics have
    // not yet been audited as part of this port.
    bool erase(int first, int second) {
        return entries_.erase(Key{first, second}) != 0;
    }

    void clear() noexcept { entries_.clear(); }
    std::size_t size() const noexcept { return entries_.size(); }
    bool empty() const noexcept { return entries_.empty(); }

    // Exposes the ordered view for deterministic diagnostics and parity tests.
    const Storage& orderedEntries() const noexcept { return entries_; }

private:
    Storage entries_;
};

} // namespace falkana::gameplay
