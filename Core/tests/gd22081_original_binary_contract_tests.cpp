#include "Gd22081OriginalBinaryContract.h"

#include <algorithm>
#include <cassert>
#include <string_view>

using namespace falkana::gd22081;

int main() {
    static_assert(kOriginalGlesImportCount == 84);
    static_assert(kSystemGlesDriverAllowed == false);
    static_assert(kOpenGlRendererFallbackAllowed == false);
    static_assert(kOriginalBinaryNeedsGlesNeededRewrite);

    const auto gles = std::find_if(
        kOriginalNeededLibraries.begin(), kOriginalNeededLibraries.end(),
        [](const OriginalNeededLibrary& item) {
            return item.soname == "libGLESv2.so";
        });
    assert(gles != kOriginalNeededLibraries.end());
    assert(!gles->mustRemainExternal);

    const auto fmod = std::find_if(
        kOriginalNeededLibraries.begin(), kOriginalNeededLibraries.end(),
        [](const OriginalNeededLibrary& item) {
            return item.soname == "libfmod.so";
        });
    assert(fmod != kOriginalNeededLibraries.end());
    assert(fmod->mustRemainExternal);

    for (const auto& imported : kGd22081GlesImports)
        assert(imported.name.starts_with("gl"));

    return 0;
}
