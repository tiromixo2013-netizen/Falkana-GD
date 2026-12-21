#include "Gd22081CCArrayStorageOps.h"
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <limits>
namespace falkana::gd22081::cocos_abi::ccarray {
namespace {
constexpr std::size_t kObjectChildIndexOffset = 0x24;
Object** objectArray(Storage* s) noexcept { return s ? reinterpret_cast<Object**>(s->objects) : nullptr; }
void retainIfPresent(Object* o) noexcept { if (o) retain(o); }
void releaseIfPresent(Object* o) noexcept { if (o) release(o); }
void setObjectChildIndex(Object* o, std::int32_t i) noexcept {
    if (o) std::memcpy(reinterpret_cast<std::byte*>(o) + kObjectChildIndexOffset, &i, sizeof(i));
}
bool allocationFits(std::uint32_t n) noexcept {
    return static_cast<std::uint64_t>(n) * sizeof(Object*) <= std::numeric_limits<std::size_t>::max();
}
}
Storage* create(std::uint32_t requestedCapacity) noexcept {
    const auto capacity = requestedCapacity == 0 ? 1 : requestedCapacity;
    if (!allocationFits(capacity)) return nullptr;
    auto* s = static_cast<Storage*>(std::malloc(sizeof(Storage)));
    if (!s) return nullptr;
    auto** objects = static_cast<Object**>(std::calloc(capacity, sizeof(Object*)));
    if (!objects) { std::free(s); return nullptr; }
    s->count=0; s->capacity=capacity; s->childIndex=-1; s->reserved0c=0;
    s->objects=reinterpret_cast<std::uintptr_t>(objects);
    return s;
}
bool ensureExtraCapacity(Storage* s, std::uint32_t extra) noexcept {
    if (!s || extra > std::numeric_limits<std::uint32_t>::max()-s->count) return false;
    const auto required=s->count+extra;
    if (required<=s->capacity) return true;
    std::uint32_t capacity=s->capacity ? s->capacity : 1;
    while (capacity<required) {
        if (capacity>std::numeric_limits<std::uint32_t>::max()/2) { capacity=required; break; }
        capacity*=2;
    }
    if (!allocationFits(capacity)) return false;
    const auto old=s->capacity;
    auto** resized=static_cast<Object**>(std::realloc(objectArray(s),static_cast<std::size_t>(capacity)*sizeof(Object*)));
    if (!resized) return false;
    std::memset(resized+old,0,static_cast<std::size_t>(capacity-old)*sizeof(Object*));
    s->objects=reinterpret_cast<std::uintptr_t>(resized); s->capacity=capacity;
    return true;
}
bool appendObject(Storage* s,Object* o) noexcept {
    if (!s || !o || !ensureExtraCapacity(s,1)) return false;
    retainIfPresent(o); objectArray(s)[s->count++]=o; return true;
}
bool insertObjectAtIndex(Storage* s,Object* o,std::uint32_t i) noexcept {
    if (!s || !o || i>s->count || !ensureExtraCapacity(s,1)) return false;
    auto** a=objectArray(s);
    if (i<s->count) std::memmove(a+i+1,a+i,static_cast<std::size_t>(s->count-i)*sizeof(Object*));
    retainIfPresent(o); a[i]=o; ++s->count; return true;
}
bool removeObjectAtIndex(Storage* s,std::uint32_t i,bool doRelease) noexcept {
    if (!s || i>=s->count) return false;
    auto** a=objectArray(s); auto* removed=a[i];
    if (doRelease) releaseIfPresent(removed);
    --s->count;
    if (i<s->count) std::memmove(a+i,a+i+1,static_cast<std::size_t>(s->count-i)*sizeof(Object*));
    return true;
}
bool fastRemoveObjectAtIndex(Storage* s,std::uint32_t i) noexcept {
    if (!s || i>=s->count) return false;
    auto** a=objectArray(s); auto* removed=a[i]; releaseIfPresent(removed);
    --s->count; a[i]=a[s->count]; return true;
}
std::int32_t indexOfObject(const Storage* s,const Object* o) noexcept {
    if (!s || !o) return -1;
    auto** a=reinterpret_cast<Object* const*>(s->objects);
    for (std::uint32_t i=0;i<s->count;++i) if (a[i]==o) return static_cast<std::int32_t>(i);
    return -1;
}
bool removeObject(Storage* s,Object* o,bool doRelease) noexcept {
    const auto i=indexOfObject(s,o);
    return i>=0 && removeObjectAtIndex(s,static_cast<std::uint32_t>(i),doRelease);
}
void updateChildIndexes(Storage* s) noexcept {
    if (!s || s->childIndex==-1) return;
    if (s->childIndex<=0) { s->childIndex=-1; return; }
    const auto oldCount=static_cast<std::uint32_t>(s->childIndex);
    auto** a=objectArray(s); std::uint32_t compact=0;
    for (std::uint32_t i=0;i<oldCount;++i) {
        auto* o=a[i]; if (!o) continue;
        if (compact!=i) a[compact]=o;
        setObjectChildIndex(o,static_cast<std::int32_t>(compact++));
    }
    s->childIndex=-1;
}
void recreateChildIndexes(Storage* s) noexcept {
    if (!s) return;
    auto** a=objectArray(s);
    for (std::uint32_t i=0;i<s->count;++i) setObjectChildIndex(a[i],static_cast<std::int32_t>(i));
}
std::int32_t objectChildIndex(const Object* o) noexcept {
    if (!o) return -1;
    std::int32_t i=-1;
    std::memcpy(&i,reinterpret_cast<const std::byte*>(o)+kObjectChildIndexOffset,sizeof(i));
    return i;
}
bool appendObjectChild(Storage* s,Object* o) noexcept {
    if (!s || !o || !ensureExtraCapacity(s,1)) return false;
    updateChildIndexes(s); const auto i=s->count;
    retainIfPresent(o); objectArray(s)[i]=o; setObjectChildIndex(o,static_cast<std::int32_t>(i)); ++s->count;
    return true;
}
bool removeObjectAtIndexChild(Storage* s,std::uint32_t i,bool doRelease) noexcept {
    if (!s || i>=s->count) return false;
    auto** a=objectArray(s); auto* removed=a[i]; setObjectChildIndex(removed,-1);
    if (doRelease) releaseIfPresent(removed);
    if (s->childIndex==-1) s->childIndex=static_cast<std::int32_t>(s->count);
    --s->count; a[i]=nullptr; return true;
}
bool fastRemoveObjectAtIndexChild(Storage* s,std::uint32_t i) noexcept {
    if (!s || i>=s->count) return false;
    auto** a=objectArray(s); const auto newCount=s->count-1;
    auto* removed=a[i]; auto* moved=a[newCount]; setObjectChildIndex(removed,-1);
    if (i!=newCount) { setObjectChildIndex(moved,static_cast<std::int32_t>(i)); a[i]=moved; }
    a[newCount]=nullptr; s->count=newCount; releaseIfPresent(removed); return true;
}
void removeAllObjects(Storage* s) noexcept {
    if (!s) return; updateChildIndexes(s); auto** a=objectArray(s);
    while (s->count!=0) { --s->count; releaseIfPresent(a[s->count]); }
}
bool containsObject(const Storage* s,const Object* o) noexcept { return indexOfObject(s,o)>=0; }
bool swapObjectsAtIndexes(Storage* s,std::uint32_t i,std::uint32_t j) noexcept {
    if (!s || i>=s->count || j>=s->count) return false;
    auto** a=objectArray(s); auto* t=a[i]; a[i]=a[j]; a[j]=t; return true;
}
void destroy(Storage*& s) noexcept {
    if (!s) return; removeAllObjects(s); std::free(objectArray(s)); std::free(s); s=nullptr;
}
} // namespace falkana::gd22081::cocos_abi::ccarray
