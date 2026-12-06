#include "Gd22081GlesImportManifest.h"

#include <array>
#include <cassert>
#include <string_view>

using namespace falkana::gd22081;

namespace {
constexpr std::array<std::string_view, 14> kShaderProgramImports{{
    "glAttachShader",
    "glCompileShader",
    "glCreateProgram",
    "glCreateShader",
    "glDeleteProgram",
    "glDeleteShader",
    "glGetProgramInfoLog",
    "glGetProgramiv",
    "glGetShaderInfoLog",
    "glGetShaderSource",
    "glGetShaderiv",
    "glLinkProgram",
    "glShaderSource",
    "glUseProgram",
}};

constexpr bool manifestContains(std::string_view name) {
    for (const auto& entry : kGd22081GlesImports)
        if (entry.name == name && entry.group == GlesImportGroup::ShaderProgram)
            return true;
    return false;
}

constexpr std::size_t shaderProgramImportCount() {
    std::size_t count = 0;
    for (const auto& entry : kGd22081GlesImports)
        if (entry.group == GlesImportGroup::ShaderProgram)
            ++count;
    return count;
}

static_assert(shaderProgramImportCount() == kShaderProgramImports.size());
static_assert([] {
    for (const auto name : kShaderProgramImports)
        if (!manifestContains(name))
            return false;
    return true;
}());
} // namespace

int main() {
    for (const auto name : kShaderProgramImports)
        assert(manifestContains(name));
    assert(shaderProgramImportCount() == 14);
    return 0;
}
