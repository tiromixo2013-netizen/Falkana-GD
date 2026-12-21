#pragma once
#include "Gd22081CocosObjectAbi.h"
#include <cstddef>
#include <vector>

namespace falkana::gd22081::cocos_abi {
class Gd22081AutoreleasePoolAdapter final {
public:
    Gd22081AutoreleasePoolAdapter() = default;
    ~Gd22081AutoreleasePoolAdapter();
    Gd22081AutoreleasePoolAdapter(const Gd22081AutoreleasePoolAdapter&) = delete;
    Gd22081AutoreleasePoolAdapter& operator=(const Gd22081AutoreleasePoolAdapter&) = delete;
    CCObjectPrefix* autorelease(CCObjectPrefix* object);
    void push();
    void pop();
    void finalize();
    void removeObject(CCObjectPrefix* object) noexcept;
    std::size_t poolCount() const noexcept { return _pools.size(); }
    std::size_t currentObjectCount() const noexcept;
    std::size_t currentAutoreleaseCount(const CCObjectPrefix* object) const noexcept;
private:
    struct Pool { std::vector<CCObjectPrefix*> objects; };
    Pool& currentPool();
    void clear(Pool& pool) noexcept;
    std::vector<Pool> _pools;
};
} // namespace falkana::gd22081::cocos_abi
