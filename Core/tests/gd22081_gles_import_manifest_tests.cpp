#include "Gd22081GlesImportManifest.h"

#include <cassert>
#include <string_view>

using namespace falkana::gd22081;

int main() {
    assert(kGd22081GlesImports.size() == 84);
    assert(hasUniqueGlesImportNames());
    for (const auto& entry : kGd22081GlesImports) {
        const auto* found = findGlesImport(entry.name);
        assert(found != nullptr);
        assert(found->name == entry.name);
        assert(found->group == entry.group);
    }
    assert(findGlesImport("glDrawElements")->group == GlesImportGroup::Draw);
    assert(findGlesImport("glGetUniformLocation")->group == GlesImportGroup::Uniform);
    assert(findGlesImport("glThisDoesNotExist") == nullptr);

    std::size_t grouped = 0;
    for (const auto group : {GlesImportGroup::Buffer, GlesImportGroup::Texture,
             GlesImportGroup::ShaderProgram, GlesImportGroup::VertexInput,
             GlesImportGroup::Draw, GlesImportGroup::Framebuffer,
             GlesImportGroup::RasterState, GlesImportGroup::Uniform,
             GlesImportGroup::QueryReadback})
        grouped += countGlesImports(group);
    assert(grouped == kGd22081GlesImports.size());
}
