#include "Gd22081OriginalGameplayBridge.h"

#include <android/log.h>
#include <link.h>
#include <elf.h>

#include <array>
#include <cmath>
#include <cstddef>
#include <cstring>
#include <mutex>
#include <condition_variable>

#if defined(__aarch64__)
namespace {
constexpr char kSoname[] = "libcocos2dcpp.so";
constexpr std::uintptr_t kUpdateElfVa = 0x0089d808;
constexpr std::array<unsigned char, 20> kExpectedBuildId{
    0xca, 0x62, 0x13, 0x23, 0xd5, 0x4c, 0x1d, 0x94, 0xf5, 0xf1,
    0x3a, 0x27, 0x78, 0xce, 0x9c, 0x8b, 0xaa, 0x31, 0xb9, 0xa8
};
constexpr char kLogTag[] = "FalkanaGameplay";

using OriginalUpdate = void (*)(void*, float);

struct ModuleLookup {
    std::uintptr_t base{0};
    OriginalUpdate update{nullptr};
    bool found{false};
    bool buildIdMatched{false};
};

bool hasExpectedBuildId(const dl_phdr_info* info) noexcept {
    for (ElfW(Half) i = 0; i < info->dlpi_phnum; ++i) {
        const auto& phdr = info->dlpi_phdr[i];
        if (phdr.p_type != PT_NOTE || phdr.p_memsz < sizeof(ElfW(Nhdr)))
            continue;

        const auto* cursor = reinterpret_cast<const unsigned char*>(
            static_cast<std::uintptr_t>(info->dlpi_addr) + phdr.p_vaddr);
        const auto* end = cursor + phdr.p_memsz;
        while (cursor + sizeof(ElfW(Nhdr)) <= end) {
            const auto* note = reinterpret_cast<const ElfW(Nhdr)*>(cursor);
            cursor += sizeof(ElfW(Nhdr));
            const std::size_t nameSize = (note->n_namesz + 3u) & ~std::size_t(3u);
            const std::size_t descSize = (note->n_descsz + 3u) & ~std::size_t(3u);
            if (cursor + nameSize + descSize > end)
                break;
            const auto* name = cursor;
            const auto* desc = cursor + nameSize;
            if (note->n_type == NT_GNU_BUILD_ID && note->n_namesz >= 3u &&
                std::memcmp(name, "GNU", 3u) == 0 &&
                note->n_descsz == kExpectedBuildId.size() &&
                std::memcmp(desc, kExpectedBuildId.data(), kExpectedBuildId.size()) == 0)
                return true;
            cursor += nameSize + descSize;
        }
    }
    return false;
}

int findOriginalModule(dl_phdr_info* info, std::size_t, void* opaque) {
    auto& lookup = *static_cast<ModuleLookup*>(opaque);
    if (!info->dlpi_name)
        return 0;
    const char* baseName = std::strrchr(info->dlpi_name, '/');
    baseName = baseName ? baseName + 1 : info->dlpi_name;
    if (std::strcmp(baseName, kSoname) != 0)
        return 0;

    lookup.found = true;
    if (!hasExpectedBuildId(info))
        return 1;

    const auto base = static_cast<std::uintptr_t>(info->dlpi_addr);
    const auto entry = base + kUpdateElfVa;
    bool executable = false;
    for (ElfW(Half) i = 0; i < info->dlpi_phnum; ++i) {
        const auto& phdr = info->dlpi_phdr[i];
        if (phdr.p_type != PT_LOAD || (phdr.p_flags & PF_X) == 0)
            continue;
        const auto begin = base + phdr.p_vaddr;
        const auto end = begin + phdr.p_memsz;
        if (entry >= begin && entry < end) {
            executable = true;
            break;
        }
    }
    if (!executable)
        return 1;

    lookup.base = base;
    lookup.update = reinterpret_cast<OriginalUpdate>(entry);
    lookup.buildIdMatched = true;
    return 1;
}
} // namespace
#else
namespace {
using OriginalUpdate = void (*)(void*, float);
struct ModuleLookup {
    std::uintptr_t base{0};
    OriginalUpdate update{nullptr};
    bool found{false};
    bool buildIdMatched{false};
};
}
#endif

namespace falkana::engine {

struct Gd22081OriginalGameplayBridge::State {
    mutable std::mutex mutex;
    void* originalLayer{nullptr};
    OriginalUpdate update{nullptr};
    std::uint64_t updateCount{0};
    std::uint32_t activeUpdates{0};
    std::condition_variable idle;
};

Gd22081OriginalGameplayBridge::State* Gd22081OriginalGameplayBridge::state() noexcept {
    static State value;
    return &value;
}

const Gd22081OriginalGameplayBridge::State*
Gd22081OriginalGameplayBridge::state() const noexcept {
    return const_cast<Gd22081OriginalGameplayBridge*>(this)->state();
}

Gd22081OriginalGameplayBridge& Gd22081OriginalGameplayBridge::instance() noexcept {
    static Gd22081OriginalGameplayBridge bridge;
    return bridge;
}

bool Gd22081OriginalGameplayBridge::bind(void* originalLayer) noexcept {
    if (!originalLayer)
        return false;
#if defined(__aarch64__)
    ModuleLookup lookup;
    dl_iterate_phdr(findOriginalModule, &lookup);
    if (!lookup.found || !lookup.buildIdMatched || !lookup.update) {
        __android_log_print(ANDROID_LOG_WARN, kLogTag,
            "Original GD gameplay not bound: %s",
            !lookup.found ? "libcocos2dcpp.so is not loaded" :
            "Geometry Dash ELF build-id does not match 2.2081");
        return false;
    }
    auto* s = state();
    std::unique_lock<std::mutex> lock(s->mutex);
    s->originalLayer = nullptr;
    s->update = nullptr;
    s->idle.wait(lock, [s] { return s->activeUpdates == 0; });
    s->originalLayer = originalLayer;
    s->update = lookup.update;
    s->updateCount = 0;
    __android_log_print(ANDROID_LOG_INFO, kLogTag,
        "Bound verified GJBaseGameLayer::update at ELF VA 0x%08lx",
        static_cast<unsigned long>(kUpdateElfVa));
    return true;
#else
    (void)originalLayer;
    return false;
#endif
}

void Gd22081OriginalGameplayBridge::unbind(void* originalLayer) noexcept {
    auto* s = state();
    std::unique_lock<std::mutex> lock(s->mutex);
    if (!originalLayer || s->originalLayer == originalLayer) {
        s->originalLayer = nullptr;
        s->update = nullptr;
        s->idle.wait(lock, [s] { return s->activeUpdates == 0; });
    }
}

bool Gd22081OriginalGameplayBridge::isBound() const noexcept {
    const auto* s = state();
    std::lock_guard<std::mutex> lock(s->mutex);
    return s->originalLayer && s->update;
}

bool Gd22081OriginalGameplayBridge::update(float delta) noexcept {
    if (!std::isfinite(delta) || delta < 0.0f)
        return false;
    void* layer = nullptr;
    OriginalUpdate function = nullptr;
    auto* s = state();
    {
        std::lock_guard<std::mutex> lock(s->mutex);
        layer = s->originalLayer;
        function = s->update;
        if (!layer || !function)
            return false;
        ++s->activeUpdates;
    }
    function(layer, delta);
    {
        std::lock_guard<std::mutex> lock(s->mutex);
        ++s->updateCount;
        --s->activeUpdates;
        if (s->activeUpdates == 0)
            s->idle.notify_all();
    }
    return true;
}

std::uint64_t Gd22081OriginalGameplayBridge::updateCount() const noexcept {
    const auto* s = state();
    std::lock_guard<std::mutex> lock(s->mutex);
    return s->updateCount;
}

extern "C" int falkanaBindOriginalGdBaseGameLayer(void* originalLayer) {
    return Gd22081OriginalGameplayBridge::instance().bind(originalLayer) ? 1 : 0;
}

extern "C" void falkanaUnbindOriginalGdBaseGameLayer(void* originalLayer) {
    Gd22081OriginalGameplayBridge::instance().unbind(originalLayer);
}

} // namespace falkana::engine
