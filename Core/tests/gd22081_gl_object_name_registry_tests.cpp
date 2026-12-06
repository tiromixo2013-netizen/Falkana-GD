#include "Gd22081GlObjectNameRegistry.h"

#include <cassert>
#include <cstdint>
#include <vector>

using namespace falkana::gd22081;

static void testGeneratedNamesAreNonzeroAndUniquePerNamespace() {
    GlObjectNameRegistry registry;
    std::vector<GlObjectNameRegistry::Name> buffers;
    std::vector<GlObjectNameRegistry::Name> textures;
    assert(registry.generate(GlObjectNamespace::Buffer, 4, buffers));
    assert(registry.generate(GlObjectNamespace::Texture, 2, textures));
    assert(buffers.size() == 4 && textures.size() == 2);
    for (auto name : buffers) {
        assert(name != 0);
        assert(registry.contains(GlObjectNamespace::Buffer, name));
    }
    for (auto name : textures) {
        assert(name != 0);
        assert(registry.contains(GlObjectNamespace::Texture, name));
    }
    // GLES object namespaces are independent; equal numeric names may coexist.
    assert(registry.reserve(GlObjectNamespace::Texture, buffers.front()));
    assert(registry.contains(GlObjectNamespace::Texture, buffers.front()));
}

static void testReserveDeleteAndZeroRules() {
    GlObjectNameRegistry registry;
    assert(!registry.reserve(GlObjectNamespace::Buffer, 0));
    assert(registry.reserve(GlObjectNamespace::Buffer, 77));
    assert(!registry.reserve(GlObjectNamespace::Buffer, 77));
    assert(registry.contains(GlObjectNamespace::Buffer, 77));
    assert(registry.erase(GlObjectNamespace::Buffer, 77));
    assert(!registry.contains(GlObjectNamespace::Buffer, 77));
    assert(!registry.erase(GlObjectNamespace::Buffer, 77));
    assert(registry.count(GlObjectNamespace::Buffer) == 0);
}

static void testInvalidNamespaceAndZeroCount() {
    GlObjectNameRegistry registry;
    std::vector<GlObjectNameRegistry::Name> names{9};
    assert(registry.generate(GlObjectNamespace::Program, 0, names));
    assert(names.empty());
    assert(!registry.generate(GlObjectNamespace::Count, 1, names));
    assert(!registry.contains(GlObjectNamespace::Count, 1));
    assert(registry.count(GlObjectNamespace::Count) == 0);
}

int main() {
    testGeneratedNamesAreNonzeroAndUniquePerNamespace();
    testReserveDeleteAndZeroRules();
    testInvalidNamespaceAndZeroCount();
}
