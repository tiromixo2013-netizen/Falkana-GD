#include "Gd22081GlesAbi.h"

static_assert(falkana::gd22081::kGd22081GlesImports.size() == 84,
              "Retail Geometry Dash 2.2081 GLES import manifest changed");
static_assert(falkana::gd22081::abi::kImportedGlesSymbolCount == 84,
              "Retail GLES ABI audit count changed");

extern "C" int falkana_vk_gles_abi_audit_count() {
    return static_cast<int>(falkana::gd22081::abi::kImportedGlesSymbolCount);
}
