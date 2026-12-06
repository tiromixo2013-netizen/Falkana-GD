#pragma once

// Host-side GL object lifetime model for shader/program names.
// Compilation, SPIR-V generation, reflection, linking and Vulkan pipelines
// are deliberately outside this class and must remain explicit failures
// until a real translator/backend is connected.
#include <cstdint>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace falkana::gd22081 {

enum class ShaderStage : std::uint8_t { Vertex, Fragment };

struct ShaderObject {
    ShaderStage stage{};
    bool deletePending{};
    bool compiled{};
    std::vector<std::uint32_t> attachedPrograms;
};

struct ProgramObject {
    bool deletePending{};
    bool linked{};
    std::vector<std::uint32_t> attachedShaders;
    std::uint64_t linkGeneration{};
};

class Gd22081ShaderProgramStore final {
public:
    bool createShader(std::uint32_t name, ShaderStage stage) {
        if (name == 0 || shaders_.find(name) != shaders_.end())
            return false;
        shaders_.emplace(name, ShaderObject{stage});
        return true;
    }

    bool createProgram(std::uint32_t name) {
        if (name == 0 || programs_.find(name) != programs_.end())
            return false;
        programs_.emplace(name, ProgramObject{});
        return true;
    }

    bool attach(std::uint32_t program, std::uint32_t shader) {
        auto p = programs_.find(program);
        auto s = shaders_.find(shader);
        if (p == programs_.end() || s == shaders_.end() ||
            p->second.deletePending || s->second.deletePending)
            return false;
        if (contains(p->second.attachedShaders, shader))
            return false;
        p->second.attachedShaders.push_back(shader);
        s->second.attachedPrograms.push_back(program);
        invalidate(p->second);
        return true;
    }

    bool detach(std::uint32_t program, std::uint32_t shader) {
        auto p = programs_.find(program);
        auto s = shaders_.find(shader);
        if (p == programs_.end() || s == shaders_.end())
            return false;
        if (!eraseOne(p->second.attachedShaders, shader))
            return false;
        eraseOne(s->second.attachedPrograms, program);
        invalidate(p->second);
        collectShader(shader);
        if (p->second.deletePending && p->second.attachedShaders.empty())
            programs_.erase(p);
        return true;
    }

    bool markShaderDelete(std::uint32_t shader) {
        auto it = shaders_.find(shader);
        if (it == shaders_.end())
            return false;
        it->second.deletePending = true;
        collectShader(shader);
        return true;
    }

    bool markProgramDelete(std::uint32_t program) {
        auto it = programs_.find(program);
        if (it == programs_.end())
            return false;
        it->second.deletePending = true;
        if (it->second.attachedShaders.empty())
            programs_.erase(it);
        return true;
    }

    bool setCompiled(std::uint32_t shader, bool success) {
        auto it = shaders_.find(shader);
        if (it == shaders_.end() || it->second.deletePending)
            return false;
        it->second.compiled = success;
        for (const auto program : it->second.attachedPrograms) {
            auto p = programs_.find(program);
            if (p != programs_.end())
                invalidate(p->second);
        }
        return true;
    }

    bool markLinked(std::uint32_t program, bool success) {
        auto it = programs_.find(program);
        if (it == programs_.end() || it->second.deletePending)
            return false;
        if (success) {
            for (const auto shader : it->second.attachedShaders) {
                auto s = shaders_.find(shader);
                if (s == shaders_.end() || !s->second.compiled)
                    return false;
            }
        }
        it->second.linked = success;
        ++it->second.linkGeneration;
        return true;
    }

    const ShaderObject* shader(std::uint32_t name) const {
        const auto it = shaders_.find(name);
        return it == shaders_.end() ? nullptr : &it->second;
    }

    const ProgramObject* program(std::uint32_t name) const {
        const auto it = programs_.find(name);
        return it == programs_.end() ? nullptr : &it->second;
    }

private:
    template<class T>
    static bool contains(const std::vector<T>& values, const T& value) {
        for (const auto& item : values)
            if (item == value) return true;
        return false;
    }

    template<class T>
    static bool eraseOne(std::vector<T>& values, const T& value) {
        for (auto it = values.begin(); it != values.end(); ++it) {
            if (*it == value) {
                values.erase(it);
                return true;
            }
        }
        return false;
    }

    static void invalidate(ProgramObject& program) {
        program.linked = false;
        ++program.linkGeneration;
    }

    void collectShader(std::uint32_t shader) {
        auto it = shaders_.find(shader);
        if (it != shaders_.end() && it->second.deletePending &&
            it->second.attachedPrograms.empty())
            shaders_.erase(it);
    }

    std::unordered_map<std::uint32_t, ShaderObject> shaders_;
    std::unordered_map<std::uint32_t, ProgramObject> programs_;
};

} // namespace falkana::gd22081
