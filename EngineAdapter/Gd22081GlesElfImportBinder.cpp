#include "Gd22081GlesAbiBridge.h"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <link.h>
#include <sys/mman.h>
#include <unistd.h>

#if defined(__aarch64__)

namespace {
struct BindRequest {
    const char* soname{};
    unsigned int patched{};
    bool found{};
    bool failed{};
};

bool hasSoname(const char* path, const char* soname) {
    if (!path || !soname || !*soname) return false;
    const char* base = std::strrchr(path, '/');
    base = base ? base + 1 : path;
    return std::strcmp(base, soname) == 0;
}

std::uintptr_t resolveDynamicPointer(std::uintptr_t base, Elf64_Addr value) {
    // Android's in-memory dynamic section can contain already-relocated
    // pointers or ELF-relative virtual addresses depending on loader version.
    return value >= base ? static_cast<std::uintptr_t>(value)
                         : base + static_cast<std::uintptr_t>(value);
}

bool inRelro(const dl_phdr_info* info, std::uintptr_t address) {
    for (Elf64_Half i = 0; i < info->dlpi_phnum; ++i) {
        const auto& phdr = info->dlpi_phdr[i];
        if (phdr.p_type != PT_GNU_RELRO) continue;
        const auto begin = static_cast<std::uintptr_t>(info->dlpi_addr) + phdr.p_vaddr;
        const auto end = begin + phdr.p_memsz;
        if (address >= begin && address < end) return true;
    }
    return false;
}

void patchRelocations(const dl_phdr_info* info, BindRequest& request,
                      const Elf64_Rela* relocations, std::size_t bytes,
                      const Elf64_Sym* symbols, const char* strings) {
    if (!relocations || !symbols || !strings || bytes < sizeof(Elf64_Rela)) return;
    const auto count = bytes / sizeof(Elf64_Rela);
    const long pageSizeRaw = sysconf(_SC_PAGESIZE);
    if (pageSizeRaw <= 0) { request.failed = true; return; }
    const auto pageSize = static_cast<std::uintptr_t>(pageSizeRaw);

    for (std::size_t i = 0; i < count; ++i) {
        const auto& relocation = relocations[i];
        const auto type = ELF64_R_TYPE(relocation.r_info);
        if (type != R_AARCH64_JUMP_SLOT && type != R_AARCH64_GLOB_DAT) continue;
        const auto symbolIndex = ELF64_R_SYM(relocation.r_info);
        const auto& symbol = symbols[symbolIndex];
        if (symbol.st_name == 0) continue;
        const char* name = strings + symbol.st_name;
        void* replacement = falkanaGetGlesProcAddress(name);
        if (!replacement) continue;

        auto* slot = reinterpret_cast<Elf64_Addr*>(
            static_cast<std::uintptr_t>(info->dlpi_addr) + relocation.r_offset);
        const auto replacementAddress = reinterpret_cast<Elf64_Addr>(replacement);
        if (*slot == replacementAddress) continue;

        const auto slotAddress = reinterpret_cast<std::uintptr_t>(slot);
        const auto page = slotAddress & ~(pageSize - 1u);
        const int restoreProtection = inRelro(info, slotAddress)
            ? PROT_READ : (PROT_READ | PROT_WRITE);
        if (mprotect(reinterpret_cast<void*>(page), pageSize,
                     PROT_READ | PROT_WRITE) != 0) {
            request.failed = true;
            continue;
        }
        *slot = replacementAddress;
        if (mprotect(reinterpret_cast<void*>(page), pageSize, restoreProtection) != 0)
            request.failed = true;
        ++request.patched;
    }
}

int visitLoadedObject(dl_phdr_info* info, std::size_t, void* opaque) {
    auto& request = *static_cast<BindRequest*>(opaque);
    if (!hasSoname(info->dlpi_name, request.soname)) return 0;
    request.found = true;

    const Elf64_Dyn* dynamic = nullptr;
    std::size_t dynamicCount = 0;
    for (Elf64_Half i = 0; i < info->dlpi_phnum; ++i) {
        const auto& phdr = info->dlpi_phdr[i];
        if (phdr.p_type == PT_DYNAMIC) {
            dynamic = reinterpret_cast<const Elf64_Dyn*>(
                static_cast<std::uintptr_t>(info->dlpi_addr) + phdr.p_vaddr);
            dynamicCount = phdr.p_memsz / sizeof(Elf64_Dyn);
            break;
        }
    }
    if (!dynamic) { request.failed = true; return 1; }

    const Elf64_Sym* symbols = nullptr;
    const char* strings = nullptr;
    const Elf64_Rela* rela = nullptr;
    std::size_t relaBytes = 0;
    const Elf64_Rela* jumpRela = nullptr;
    std::size_t jumpRelaBytes = 0;
    for (std::size_t i = 0; i < dynamicCount && dynamic[i].d_tag != DT_NULL; ++i) {
        switch (dynamic[i].d_tag) {
        case DT_SYMTAB:
            symbols = reinterpret_cast<const Elf64_Sym*>(
                resolveDynamicPointer(info->dlpi_addr, dynamic[i].d_un.d_ptr));
            break;
        case DT_STRTAB:
            strings = reinterpret_cast<const char*>(
                resolveDynamicPointer(info->dlpi_addr, dynamic[i].d_un.d_ptr));
            break;
        case DT_RELA:
            rela = reinterpret_cast<const Elf64_Rela*>(
                resolveDynamicPointer(info->dlpi_addr, dynamic[i].d_un.d_ptr));
            break;
        case DT_RELASZ: relaBytes = dynamic[i].d_un.d_val; break;
        case DT_JMPREL:
            jumpRela = reinterpret_cast<const Elf64_Rela*>(
                resolveDynamicPointer(info->dlpi_addr, dynamic[i].d_un.d_ptr));
            break;
        case DT_PLTRELSZ: jumpRelaBytes = dynamic[i].d_un.d_val; break;
        default: break;
        }
    }
    if (!symbols || !strings) { request.failed = true; return 1; }
    patchRelocations(info, request, rela, relaBytes, symbols, strings);
    patchRelocations(info, request, jumpRela, jumpRelaBytes, symbols, strings);
    return 1; // Stop after the requested SONAME was visited.
}
} // namespace

extern "C" int falkanaBindGlesImportsForLibrary(const char* soname,
                                                  unsigned int* patchedCount) {
    if (patchedCount) *patchedCount = 0;
    if (!soname || !*soname) {
        falkana::engine::Gd22081GlesAbiBridge::instance().setError(0x0501);
        return 0;
    }
    BindRequest request{soname};
    dl_iterate_phdr(visitLoadedObject, &request);
    if (patchedCount) *patchedCount = request.patched;
    return request.found && !request.failed ? 1 : 0;
}

#else

extern "C" int falkanaBindGlesImportsForLibrary(const char*, unsigned int* patchedCount) {
    if (patchedCount) *patchedCount = 0;
    return 0;
}

#endif
