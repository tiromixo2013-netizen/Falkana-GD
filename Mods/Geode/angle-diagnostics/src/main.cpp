#include <Geode/Geode.hpp>
#include <Geode/modify/CCDirector.hpp>
#include <dlfcn.h>
#include <link.h>
#include <elf.h>
#include <unordered_set>
#include <vector>
#include <cstring>
#include <atomic>
#include <cstdint>
#include "angle_bridge_api.h"
#include "angle_vulkan_probe.hpp"
#include <thread>
#include <string>

using namespace geode::prelude;

namespace {
using EDisplay = void*;
using EContext = void*;
using EInt = int;
using EEnum = unsigned int;
using GetCurrentDisplay = EDisplay (*)();
using GetCurrentContext = EContext (*)();
using QueryString = const char* (*)(EDisplay, EInt);
using GetString = const unsigned char* (*)(EEnum);

constexpr EInt FALKANA_EGL_VENDOR = 0x3053;
constexpr EInt FALKANA_EGL_VERSION = 0x3054;
constexpr EEnum FALKANA_GL_VENDOR = 0x1F00;
constexpr EEnum FALKANA_GL_RENDERER = 0x1F01;
constexpr EEnum FALKANA_GL_VERSION = 0x1F02;

void reportSymbolOwner(const char* name, void* address) {
    Dl_info info{};
    if (address && dladdr(address, &info) && info.dli_fname) {
        log::info("FALKANA_OWNER symbol={} provider={} symbol_name={}",
            name, info.dli_fname,
            info.dli_sname ? info.dli_sname : "unknown");
    } else {
        log::warn("FALKANA_OWNER symbol={} provider=UNKNOWN", name);
    }
}

struct LoadedLibraryState {
    bool angleEgl = false;
    bool angleGles = false;
    bool systemEgl = false;
    bool systemGles = false;
    bool cocos = false;
    bool vulkan = false;
};

int inspectLoadedLibrary(dl_phdr_info* info, size_t, void* opaque) {
    auto* state = static_cast<LoadedLibraryState*>(opaque);
    const char* path = info->dlpi_name ? info->dlpi_name : "";
    if (!*path) return 0;
    if (std::strstr(path, "libEGL_angle.so")) state->angleEgl = true;
    if (std::strstr(path, "libGLESv2_angle.so")) state->angleGles = true;
    if (std::strstr(path, "libEGL.so")) state->systemEgl = true;
    if (std::strstr(path, "libGLESv2.so")) state->systemGles = true;
    if (std::strstr(path, "libcocos2dcpp.so")) state->cocos = true;
    if (std::strstr(path, "libvulkan.so")) state->vulkan = true;
    return 0;
}

void inspectLoadedGraphicsLibraries() {
    LoadedLibraryState state{};
    dl_iterate_phdr(inspectLoadedLibrary, &state);
    log::info("FALKANA_MODULES ANGLE_EGL={} ANGLE_GLES={} system_EGL={} system_GLES={} Cocos={} Vulkan_loader={}",
        state.angleEgl ? "LOADED" : "ABSENT",
        state.angleGles ? "LOADED" : "ABSENT",
        state.systemEgl ? "LOADED" : "ABSENT",
        state.systemGles ? "LOADED" : "ABSENT",
        state.cocos ? "LOADED" : "ABSENT",
        state.vulkan ? "LOADED" : "ABSENT");
    if (!state.angleEgl || !state.angleGles) {
        log::warn("FALKANA_MODULES packaged ANGLE EGL/GLES pair is not fully loaded in the Geometry Dash process");
    }
}

void logBridgeSnapshot() {
    auto get = reinterpret_cast<FalkanaAngleGetDiagnosticsV1Fn>(
        dlsym(RTLD_DEFAULT, "falkana_angle_get_diagnostics_v1"));
    if (!get) {
        log::warn("FALKANA_BRIDGE export missing; EGL/GLES route is NOT_VERIFIED");
        return;
    }
    const auto* d = get();
    if (!d || d->abi_version != FALKANA_ANGLE_BRIDGE_ABI_V1 ||
        d->struct_size < sizeof(FalkanaAngleDiagnosticsV1)) {
        log::error("FALKANA_BRIDGE ABI mismatch");
        return;
    }

    const auto f = d->flags;
    auto has = [f](std::uint32_t bit) { return (f & bit) != 0; };
    log::info("FALKANA_BRIDGE ABI={} flags=0x{:08X} startup_requested={}",
        d->abi_version, f, d->startup_requested ? "ON" : "OFF");
    log::info("FALKANA_BRIDGE bootstrap={} EGL_context={} GLES_dispatch={} Cocos_DSO={}",
        has(FALKANA_ANGLE_BOOTSTRAP_LOADED) ? "PASS" : "NO",
        has(FALKANA_ANGLE_EGL_CONTEXT_ANGLE) ? "ANGLE" : "NOT_VERIFIED",
        has(FALKANA_ANGLE_GLES_DISPATCH_ANGLE) ? "ANGLE" : "NOT_VERIFIED",
        has(FALKANA_ANGLE_COCOS_LIBRARY_VERIFIED) ? "VERIFIED" : "NOT_VERIFIED");
    log::info("FALKANA_BRIDGE backend={} Vulkan_queue={} frame_present={}",
        has(FALKANA_ANGLE_VULKAN_BACKEND) ? "VULKAN" : "NOT_VERIFIED",
        has(FALKANA_ANGLE_VULKAN_QUEUE_SUBMITTED) ? "PASS" : "NOT_VERIFIED",
        has(FALKANA_ANGLE_FRAME_PRESENTED) ? "PASS" : "NOT_VERIFIED");
    log::info("FALKANA_BRIDGE EGL_vendor={} EGL_version={}",
        d->egl_vendor, d->egl_version);
    log::info("FALKANA_BRIDGE GL_vendor={} renderer={} version={}",
        d->gl_vendor, d->gl_renderer, d->gl_version);
    log::info("FALKANA_BRIDGE Vulkan_device={}", d->vulkan_device);
    if (d->last_error[0]) log::error("FALKANA_BRIDGE last_error={}", d->last_error);
    if (has(FALKANA_ANGLE_FALLBACK_SYSTEM_GLES))
        log::warn("FALKANA_BRIDGE original system GLES fallback is active");
}


struct CocosRelocAudit {
    std::uintptr_t base = 0;
    const char* path = nullptr;
    const Elf64_Sym* symtab = nullptr;
    const char* strtab = nullptr;
    const Elf64_Rela* rela = nullptr;
    std::size_t relaCount = 0;
    const Elf64_Rel* rel = nullptr;
    std::size_t relCount = 0;
    const Elf64_Rela* jmprela = nullptr;
    std::size_t jmprelaCount = 0;
    const Elf64_Rel* jmprel = nullptr;
    std::size_t jmprelCount = 0;
    std::size_t strtabSize = 0;
    std::vector<std::pair<std::uintptr_t, std::size_t>> loadRanges;
};

bool mappedRange(const CocosRelocAudit& a, std::uintptr_t address, std::size_t size) {
    if (!address || !size || address + size < address) return false;
    for (const auto& range : a.loadRanges) {
        if (address >= range.first && address + size <= range.first + range.second) return true;
    }
    return false;
}

int findCocosRelocations(dl_phdr_info* info, size_t, void* opaque) {
    auto* audit = static_cast<CocosRelocAudit*>(opaque);
    const char* path = info->dlpi_name ? info->dlpi_name : "";
    if (!std::strstr(path, "libcocos2dcpp.so")) return 0;
    audit->base = static_cast<std::uintptr_t>(info->dlpi_addr);
    audit->path = path;
    const Elf64_Dyn* dyn = nullptr;
    std::size_t dynSize = 0;
    for (ElfW(Half) i = 0; i < info->dlpi_phnum; ++i) {
        const auto& ph = info->dlpi_phdr[i];
        if (ph.p_type == PT_LOAD && ph.p_memsz) {
            const auto start = audit->base + static_cast<std::uintptr_t>(ph.p_vaddr);
            if (start >= audit->base && ph.p_memsz <= UINTPTR_MAX - start) {
                audit->loadRanges.emplace_back(start, static_cast<std::size_t>(ph.p_memsz));
            }
        }
        if (ph.p_type == PT_DYNAMIC) {
            dyn = reinterpret_cast<const Elf64_Dyn*>(audit->base + ph.p_vaddr);
            dynSize = static_cast<std::size_t>(ph.p_memsz);
        }
    }
    if (!dyn || dynSize < sizeof(Elf64_Dyn) ||
        !mappedRange(*audit, reinterpret_cast<std::uintptr_t>(dyn), dynSize)) return 1;
    auto normalizeDynamicAddress = [&](std::uintptr_t value) -> std::uintptr_t {
        if (!value) return 0;
        if (mappedRange(*audit, value, 1)) return value;
        if (value <= UINTPTR_MAX - audit->base) {
            const auto relocated = audit->base + value;
            if (mappedRange(*audit, relocated, 1)) return relocated;
        }
        return 0;
    };
    std::uintptr_t sym = 0, str = 0, rela = 0, rel = 0, jmp = 0;
    std::size_t relasz = 0, relsz = 0, pltsz = 0, strsz = 0, relaent = sizeof(Elf64_Rela), relent = sizeof(Elf64_Rel);
    Elf64_Sxword pltrel = DT_RELA;
    const auto dynCount = dynSize / sizeof(Elf64_Dyn);
    bool foundDynNull = false;
    for (std::size_t i = 0; i < dynCount; ++i) {
        const auto* d = dyn + i;
        if (d->d_tag == DT_NULL) { foundDynNull = true; break; }
        switch (d->d_tag) {
            case DT_SYMTAB: sym = normalizeDynamicAddress(static_cast<std::uintptr_t>(d->d_un.d_ptr)); break;
            case DT_STRTAB: str = normalizeDynamicAddress(static_cast<std::uintptr_t>(d->d_un.d_ptr)); break;
            case DT_STRSZ: strsz = d->d_un.d_val; break;
            case DT_RELA: rela = normalizeDynamicAddress(static_cast<std::uintptr_t>(d->d_un.d_ptr)); break;
            case DT_RELASZ: relasz = d->d_un.d_val; break;
            case DT_RELAENT: relaent = d->d_un.d_val; break;
            case DT_REL: rel = normalizeDynamicAddress(static_cast<std::uintptr_t>(d->d_un.d_ptr)); break;
            case DT_RELSZ: relsz = d->d_un.d_val; break;
            case DT_RELENT: relent = d->d_un.d_val; break;
            case DT_JMPREL: jmp = normalizeDynamicAddress(static_cast<std::uintptr_t>(d->d_un.d_ptr)); break;
            case DT_PLTRELSZ: pltsz = d->d_un.d_val; break;
            case DT_PLTREL: pltrel = d->d_un.d_val; break;
            default: break;
        }
    }
    if (!foundDynNull || !sym || !str) return 1;
    audit->symtab = reinterpret_cast<const Elf64_Sym*>(sym);
    audit->strtab = reinterpret_cast<const char*>(str);
    audit->strtabSize = strsz;
    if (!mappedRange(*audit, reinterpret_cast<std::uintptr_t>(audit->symtab), sizeof(Elf64_Sym)) ||
        !mappedRange(*audit, reinterpret_cast<std::uintptr_t>(audit->strtab), strsz) || strsz == 0) return 1;
    if (rela && relasz && relaent == sizeof(Elf64_Rela) &&
        relasz % sizeof(Elf64_Rela) == 0 && mappedRange(*audit, rela, relasz)) {
        audit->rela = reinterpret_cast<const Elf64_Rela*>(rela);
        audit->relaCount = relasz / sizeof(Elf64_Rela);
    }
    if (rel && relsz && relent == sizeof(Elf64_Rel) &&
        relsz % sizeof(Elf64_Rel) == 0 && mappedRange(*audit, rel, relsz)) {
        audit->rel = reinterpret_cast<const Elf64_Rel*>(rel);
        audit->relCount = relsz / sizeof(Elf64_Rel);
    }
    if (jmp && pltsz) {
        if (pltrel == DT_RELA && pltsz % sizeof(Elf64_Rela) == 0 && mappedRange(*audit, jmp, pltsz)) {
            audit->jmprela = reinterpret_cast<const Elf64_Rela*>(jmp);
            audit->jmprelaCount = pltsz / sizeof(Elf64_Rela);
        } else if (pltrel == DT_REL && pltsz % sizeof(Elf64_Rel) == 0 && mappedRange(*audit, jmp, pltsz)) {
            audit->jmprel = reinterpret_cast<const Elf64_Rel*>(jmp);
            audit->jmprelCount = pltsz / sizeof(Elf64_Rel);
        }
    }
    return 1;
}

bool isGlesImport(const char* name) {
    return name && name[0] == 'g' && name[1] == 'l' &&
        name[2] >= 'A' && name[2] <= 'Z';
}

void auditRelocationEntry(const CocosRelocAudit& a, std::uint64_t offset,
                          std::uint64_t info, std::unordered_set<std::string>& seen,
                          std::size_t& total, std::size_t& owned) {
    const auto index = ELF64_R_SYM(info);
    if (!a.symtab || !a.strtab || index == 0) return;
    const auto symBase = reinterpret_cast<std::uintptr_t>(a.symtab);
    if (index > (UINTPTR_MAX - symBase) / sizeof(Elf64_Sym)) return;
    const std::uintptr_t symAddress = symBase + static_cast<std::uintptr_t>(index) * sizeof(Elf64_Sym);
    if (!mappedRange(a, symAddress, sizeof(Elf64_Sym))) return;
    const auto nameOffset = a.symtab[index].st_name;
    if (nameOffset >= a.strtabSize) return;
    const char* name = a.strtab + nameOffset;
    const auto remaining = a.strtabSize - nameOffset;
    if (!std::memchr(name, '\0', remaining) || !isGlesImport(name) || !seen.insert(name).second) return;
    ++total;
    if (offset > UINTPTR_MAX - a.base) {
        log::warn("FALKANA_GLES_RELOC symbol={} provider=UNRESOLVED reason=relocation_address_overflow", name);
        return;
    }
    void** slot = reinterpret_cast<void**>(a.base + static_cast<std::uintptr_t>(offset));
    Dl_info owner{};
    const bool resolved = mappedRange(a, reinterpret_cast<std::uintptr_t>(slot), sizeof(void*)) &&
        *slot && dladdr(*slot, &owner) && owner.dli_fname;
    if (resolved) {
        ++owned;
        log::info("FALKANA_GLES_RELOC symbol={} provider={} address={}",
            name, owner.dli_fname, *slot);
    } else {
        log::warn("FALKANA_GLES_RELOC symbol={} provider=UNRESOLVED", name);
    }
}

void inspectCocosGlesRelocations() {
    CocosRelocAudit a{};
    dl_iterate_phdr(findCocosRelocations, &a);
    if (!a.path) {
        log::warn("FALKANA_GLES_RELOC Cocos DSO not found");
        return;
    }
    std::unordered_set<std::string> seen;
    std::size_t total = 0, owned = 0;
    auto rela = [&](const Elf64_Rela* p, std::size_t n) {
        for (std::size_t i = 0; p && i < n; ++i)
            auditRelocationEntry(a, p[i].r_offset, p[i].r_info, seen, total, owned);
    };
    auto rel = [&](const Elf64_Rel* p, std::size_t n) {
        for (std::size_t i = 0; p && i < n; ++i)
            auditRelocationEntry(a, p[i].r_offset, p[i].r_info, seen, total, owned);
    };
    rela(a.rela, a.relaCount); rel(a.rel, a.relCount);
    rela(a.jmprela, a.jmprelaCount); rel(a.jmprel, a.jmprelCount);
    log::info("FALKANA_GLES_RELOC summary cocos={} unique_GLES_imports={} resolved={} unresolved={}",
        a.path, total, owned, total - owned);
    log::info("FALKANA_GLES_RELOC read_only=YES GOT_modified=NO EGL_context_modified=NO");
}

void inspectCurrentContext() {
    auto getDisplay = reinterpret_cast<GetCurrentDisplay>(
        dlsym(RTLD_DEFAULT, "eglGetCurrentDisplay"));
    auto getContext = reinterpret_cast<GetCurrentContext>(
        dlsym(RTLD_DEFAULT, "eglGetCurrentContext"));
    auto queryString = reinterpret_cast<QueryString>(
        dlsym(RTLD_DEFAULT, "eglQueryString"));
    auto getString = reinterpret_cast<GetString>(
        dlsym(RTLD_DEFAULT, "glGetString"));
    auto swapBuffers = dlsym(RTLD_DEFAULT, "eglSwapBuffers");

    if (!getDisplay || !getContext || !queryString || !getString) {
        log::warn("FALKANA_CONTEXT EGL/GL query exports unavailable");
        reportSymbolOwner("eglGetCurrentContext", reinterpret_cast<void*>(getContext));
        reportSymbolOwner("glGetString", reinterpret_cast<void*>(getString));
        return;
    }

    const auto display = getDisplay();
    const auto context = getContext();
    if (!display || !context) {
        log::warn("FALKANA_CONTEXT no current EGL display/context on Cocos render thread");
        return;
    }

    const auto eglVendor = queryString(display, FALKANA_EGL_VENDOR);
    const auto eglVersion = queryString(display, FALKANA_EGL_VERSION);
    const auto glVendor = reinterpret_cast<const char*>(getString(FALKANA_GL_VENDOR));
    const auto glRenderer = reinterpret_cast<const char*>(getString(FALKANA_GL_RENDERER));
    const auto glVersion = reinterpret_cast<const char*>(getString(FALKANA_GL_VERSION));

    log::info("FALKANA_CONTEXT current_display={} current_context={}", display, context);
    log::info("FALKANA_CONTEXT EGL_vendor={} EGL_version={}",
        eglVendor ? eglVendor : "unknown",
        eglVersion ? eglVersion : "unknown");
    log::info("FALKANA_CONTEXT GL_vendor={} renderer={} version={}",
        glVendor ? glVendor : "unknown",
        glRenderer ? glRenderer : "unknown",
        glVersion ? glVersion : "unknown");

    reportSymbolOwner("eglGetCurrentContext", reinterpret_cast<void*>(getContext));
    reportSymbolOwner("eglSwapBuffers", swapBuffers);
    reportSymbolOwner("glGetString", reinterpret_cast<void*>(getString));
    log::info("FALKANA_CONTEXT symbol providers are diagnostic only; they do not prove Cocos GOT relocation ownership");
}
}

class $modify(FalkanaProbeDirector, CCDirector) {
    void drawScene() {
        static std::atomic<bool> reported{false};
        if (!reported.exchange(true) && Mod::get()->getSettingValue<bool>("diagnostic-report")) {
            log::info("========== FALKANA ANGLE CONTEXT PROBE v0.5.1 ==========");
            log::info("FALKANA_PROBE first Cocos draw reached; read-only inspection on render thread");
            log::info("FALKANA_PROBE no game-context detours or renderer switch; optional ANGLE pbuffer runs separately");
            inspectLoadedGraphicsLibraries();
            inspectCurrentContext();
            inspectCocosGlesRelocations();
            logBridgeSnapshot();
            log::info("=========================================================");
        }
        CCDirector::drawScene();
    }
};

std::atomic<bool> probeRunning{false};

void startAngleVulkanProbe() {
    bool expected = false;
    if (!probeRunning.compare_exchange_strong(expected, true)) {
        log::warn("FALKANA_ANGLE_PROBE already running; duplicate request ignored");
        return;
    }
    const auto angleDir = (Mod::get()->getResourcesDir() / "arm64-v8a").string();
    std::thread([angleDir] {
        log::info("FALKANA_ANGLE_PROBE starting isolated Vulkan pbuffer test on worker thread");
        const auto report = runFalkanaAngleVulkanProbe(angleDir);
        log::info("{}", report);
        probeRunning.store(false);
    }).detach();
}

$on_mod(Loaded) {
    log::info("FALKANA_PROBE v0.5.1 loaded; read-only game diagnostics plus optional isolated ANGLE Vulkan test");
    if (Mod::get()->getSettingValue<bool>("angle-vulkan-probe")) {
        startAngleVulkanProbe();
    }
    listenForSettingChanges<bool>("angle-vulkan-probe", [](bool enabled) {
        if (enabled) startAngleVulkanProbe();
    });
}
