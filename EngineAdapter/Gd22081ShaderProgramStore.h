#pragma once

// GLES2 shader/program name lifetime model. Compilation, reflection, linking
// and Vulkan pipeline creation remain explicit backend responsibilities.
#include <cstdint>
#include <string>
#include <unordered_map>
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
    std::unordered_map<std::string, int> uniformLocations;
    std::unordered_map<std::string, int> attributeLocations;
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

    bool attach(std::uint32_t programName, std::uint32_t shaderName) {
        auto p = programs_.find(programName);
        auto s = shaders_.find(shaderName);
        if (p == programs_.end() || s == shaders_.end() ||
            p->second.deletePending || s->second.deletePending ||
            contains(p->second.attachedShaders, shaderName))
            return false;
        p->second.attachedShaders.push_back(shaderName);
        s->second.attachedPrograms.push_back(programName);
        invalidate(p->second);
        return true;
    }

    bool detach(std::uint32_t programName, std::uint32_t shaderName) {
        auto p = programs_.find(programName);
        auto s = shaders_.find(shaderName);
        if (p == programs_.end() || s == shaders_.end() ||
            !eraseOne(p->second.attachedShaders, shaderName))
            return false;
        eraseOne(s->second.attachedPrograms, programName);
        invalidate(p->second);
        collectShader(shaderName);
        return true;
    }

    bool markShaderDelete(std::uint32_t shaderName) {
        auto it = shaders_.find(shaderName);
        if (it == shaders_.end())
            return false;
        it->second.deletePending = true;
        collectShader(shaderName);
        return true;
    }

    // GLES defers deleting a program while it is the current program.
    // Its attached shaders are detached only when the program is actually
    // destroyed, not merely because its delete flag was set.
    bool markProgramDelete(std::uint32_t programName) {
        auto it = programs_.find(programName);
        if (it == programs_.end())
            return false;
        it->second.deletePending = true;
        if (currentProgram_ != programName)
            destroyProgram(programName);
        return true;
    }

    // name==0 unbinds. A non-zero program must exist and be successfully
    // linked. Switching away collects a previously delete-pending program.
    bool useProgram(std::uint32_t programName) {
        if (programName == currentProgram_)
            return true;
        if (programName != 0) {
            const auto next = programs_.find(programName);
            if (next == programs_.end() || next->second.deletePending ||
                !next->second.linked)
                return false;
        }

        const std::uint32_t previous = currentProgram_;
        currentProgram_ = programName;
        if (previous != 0) {
            const auto old = programs_.find(previous);
            if (old != programs_.end() && old->second.deletePending)
                destroyProgram(previous);
        }
        return true;
    }

    bool setCompiled(std::uint32_t shaderName, bool success) {
        auto it = shaders_.find(shaderName);
        if (it == shaders_.end() || it->second.deletePending)
            return false;
        it->second.compiled = success;
        for (const auto programName : it->second.attachedPrograms) {
            auto p = programs_.find(programName);
            if (p != programs_.end())
                invalidate(p->second);
        }
        return true;
    }

    bool markLinked(std::uint32_t programName, bool success) {
        auto it = programs_.find(programName);
        if (it == programs_.end() || it->second.deletePending)
            return false;
        if (success) {
            bool hasVertex = false;
            bool hasFragment = false;
            for (const auto shaderName : it->second.attachedShaders) {
                const auto s = shaders_.find(shaderName);
                if (s == shaders_.end() || !s->second.compiled)
                    return false;
                hasVertex = hasVertex || s->second.stage == ShaderStage::Vertex;
                hasFragment = hasFragment || s->second.stage == ShaderStage::Fragment;
            }
            // GLES2 graphics programs require both programmable stages.
            if (!hasVertex || !hasFragment)
                return false;
        }
        it->second.linked = success;
        ++it->second.linkGeneration;
        it->second.uniformLocations.clear();
        it->second.attributeLocations.clear();
        return true;
    }

    // Locations are supplied by the real linker/reflection backend. This
    // store never invents locations; missing/inactive names return GLES -1.
    bool setUniformLocation(std::uint32_t programName, const std::string& name, int location) {
        auto p = programs_.find(programName);
        if (p == programs_.end() || !p->second.linked || name.empty() || location < 0)
            return false;
        p->second.uniformLocations[name] = location;
        return true;
    }

    bool setAttributeLocation(std::uint32_t programName, const std::string& name, int location) {
        auto p = programs_.find(programName);
        if (p == programs_.end() || !p->second.linked || name.empty() || location < 0)
            return false;
        p->second.attributeLocations[name] = location;
        return true;
    }

    int uniformLocation(std::uint32_t programName, const std::string& name) const {
        const auto p = programs_.find(programName);
        if (p == programs_.end() || !p->second.linked)
            return -1;
        const auto it = p->second.uniformLocations.find(name);
        return it == p->second.uniformLocations.end() ? -1 : it->second;
    }

    int attributeLocation(std::uint32_t programName, const std::string& name) const {
        const auto p = programs_.find(programName);
        if (p == programs_.end() || !p->second.linked)
            return -1;
        const auto it = p->second.attributeLocations.find(name);
        return it == p->second.attributeLocations.end() ? -1 : it->second;
    }

    std::uint32_t currentProgram() const { return currentProgram_; }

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
        program.uniformLocations.clear();
        program.attributeLocations.clear();
    }

    void collectShader(std::uint32_t shaderName) {
        auto it = shaders_.find(shaderName);
        if (it != shaders_.end() && it->second.deletePending &&
            it->second.attachedPrograms.empty())
            shaders_.erase(it);
    }

    void destroyProgram(std::uint32_t programName) {
        auto p = programs_.find(programName);
        if (p == programs_.end())
            return;
        const auto attached = p->second.attachedShaders;
        programs_.erase(p);
        if (currentProgram_ == programName)
            currentProgram_ = 0;
        for (const auto shaderName : attached) {
            auto s = shaders_.find(shaderName);
            if (s != shaders_.end()) {
                eraseOne(s->second.attachedPrograms, programName);
                collectShader(shaderName);
            }
        }
    }

    std::unordered_map<std::uint32_t, ShaderObject> shaders_;
    std::unordered_map<std::uint32_t, ProgramObject> programs_;
    std::uint32_t currentProgram_{0};
};

} // namespace falkana::gd22081
