#pragma once

#include "Gd22081ShaderProgramStore.h"
#include "Gd22081ShaderSourceCapture.h"

#include <cstdint>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace falkana::gd22081 {

struct GdShaderCompileResult {
    bool success{false};
    std::vector<std::uint32_t> spirv;
    std::string infoLog;
};

struct GdCompiledShaderView {
    std::uint32_t name{};
    ShaderStage stage{};
    const std::vector<std::uint32_t>* spirv{};
};

class IGd22081ShaderCompileBackend {
public:
    virtual ~IGd22081ShaderCompileBackend() = default;
    virtual GdShaderCompileResult compile(
        ShaderStage stage, const std::vector<std::string>& sourceFragments) = 0;
};

struct GdNamedLocation {
    std::string name;
    int location{-1};
};

struct GdProgramLinkResult {
    bool success{false};
    std::string infoLog;
    std::vector<GdNamedLocation> uniforms;
    std::vector<GdNamedLocation> attributes;
};

class IGd22081ProgramLinkBackend {
public:
    virtual ~IGd22081ProgramLinkBackend() = default;
    virtual GdProgramLinkResult link(
        const std::vector<GdCompiledShaderView>& shaders) = 0;
};

// State/API bridge for the original GLES shader/program entry points.
// The injected backends must be real ANGLE/Vulkan implementations in production;
// absent or failing backends never produce successful compile/link status.
class Gd22081ShaderProgramApi final {
public:
    Gd22081ShaderProgramApi(
        Gd22081ShaderProgramStore& store,
        Gd22081ShaderSourceCapture& sourceCapture,
        IGd22081ShaderCompileBackend& compiler,
        IGd22081ProgramLinkBackend& linker)
        : store_(store), sourceCapture_(sourceCapture),
          compiler_(compiler), linker_(linker) {}

    bool createShader(std::uint32_t name, ShaderStage stage) {
        return store_.createShader(name, stage);
    }

    bool createProgram(std::uint32_t name) {
        return store_.createProgram(name);
    }

    bool shaderSource(std::uint32_t shader, int count,
                      const char* const* strings, const int* lengths = nullptr) {
        if (store_.shader(shader) == nullptr)
            return false;
        if (!sourceCapture_.capture(shader, count, strings, lengths))
            return false;
        compileResults_.erase(shader);
        shaderLogs_.erase(shader);
        store_.setCompiled(shader, false);
        return true;
    }

    bool compileShader(std::uint32_t shader) {
        const ShaderObject* object = store_.shader(shader);
        if (object == nullptr || object->deletePending)
            return false;

        CapturedShaderSource captured;
        if (!sourceCapture_.find(shader, captured) || captured.fragments.empty()) {
            store_.setCompiled(shader, false);
            compileResults_.erase(shader);
            shaderLogs_[shader] = "No GLSL ES source was supplied";
            return false;
        }

        GdShaderCompileResult result = compiler_.compile(object->stage, captured.fragments);
        const bool success = result.success && !result.spirv.empty();
        if (result.success && result.spirv.empty())
            result.infoLog += "Compiler returned success without a SPIR-V module";
        result.success = success;

        store_.setCompiled(shader, success);
        if (success)
            compileResults_[shader] = std::move(result.spirv);
        else
            compileResults_.erase(shader);
        shaderLogs_[shader] = std::move(result.infoLog);
        return success;
    }

    bool attachShader(std::uint32_t program, std::uint32_t shader) {
        return store_.attach(program, shader);
    }

    bool detachShader(std::uint32_t program, std::uint32_t shader) {
        if (!store_.detach(program, shader))
            return false;
        collectShaderSidecars(shader);
        return true;
    }

    bool linkProgram(std::uint32_t programName) {
        const ProgramObject* program = store_.program(programName);
        if (program == nullptr || program->deletePending)
            return false;

        std::vector<GdCompiledShaderView> modules;
        modules.reserve(program->attachedShaders.size());
        for (const std::uint32_t shaderName : program->attachedShaders) {
            const ShaderObject* shader = store_.shader(shaderName);
            const auto module = compileResults_.find(shaderName);
            if (shader == nullptr || !shader->compiled ||
                module == compileResults_.end()) {
                store_.markLinked(programName, false);
                programLogs_[programName] = "An attached shader has no successful compiled module";
                return false;
            }
            modules.push_back({shaderName, shader->stage, &module->second});
        }

        GdProgramLinkResult result = linker_.link(modules);
        if (!result.success) {
            store_.markLinked(programName, false);
            programLogs_[programName] = std::move(result.infoLog);
            return false;
        }

        if (!store_.markLinked(programName, true)) {
            programLogs_[programName] = "GLES2 program requires successfully compiled vertex and fragment shaders";
            return false;
        }

        for (const auto& item : result.uniforms) {
            if (!store_.setUniformLocation(programName, item.name, item.location)) {
                store_.markLinked(programName, false);
                programLogs_[programName] = "Invalid uniform reflection location";
                return false;
            }
        }
        for (const auto& item : result.attributes) {
            if (!store_.setAttributeLocation(programName, item.name, item.location)) {
                store_.markLinked(programName, false);
                programLogs_[programName] = "Invalid attribute reflection location";
                return false;
            }
        }

        programLogs_[programName] = std::move(result.infoLog);
        return true;
    }

    bool useProgram(std::uint32_t programName) {
        const std::uint32_t previous = store_.currentProgram();
        if (!store_.useProgram(programName))
            return false;
        if (previous != 0 && store_.program(previous) == nullptr)
            programLogs_.erase(previous);
        return true;
    }

    bool deleteShader(std::uint32_t shader) {
        if (!store_.markShaderDelete(shader))
            return false;
        collectShaderSidecars(shader);
        return true;
    }

    bool deleteProgram(std::uint32_t program) {
        if (!store_.markProgramDelete(program))
            return false;
        if (store_.program(program) == nullptr)
            programLogs_.erase(program);
        return true;
    }

    std::string shaderSourceText(std::uint32_t shader) const {
        CapturedShaderSource captured;
        if (!sourceCapture_.find(shader, captured))
            return {};
        std::string result;
        result.reserve(captured.byteCount);
        for (const auto& fragment : captured.fragments)
            result.append(fragment);
        return result;
    }

    const std::string& shaderInfoLog(std::uint32_t shader) const {
        static const std::string empty;
        const auto it = shaderLogs_.find(shader);
        return it == shaderLogs_.end() ? empty : it->second;
    }

    const std::string& programInfoLog(std::uint32_t program) const {
        static const std::string empty;
        const auto it = programLogs_.find(program);
        return it == programLogs_.end() ? empty : it->second;
    }

    bool shaderCompileStatus(std::uint32_t shader) const {
        const ShaderObject* object = store_.shader(shader);
        return object != nullptr && object->compiled;
    }

    bool shaderDeleteStatus(std::uint32_t shader) const {
        const ShaderObject* object = store_.shader(shader);
        return object != nullptr && object->deletePending;
    }

    bool programLinkStatus(std::uint32_t program) const {
        const ProgramObject* object = store_.program(program);
        return object != nullptr && object->linked;
    }

    bool programDeleteStatus(std::uint32_t program) const {
        const ProgramObject* object = store_.program(program);
        return object != nullptr && object->deletePending;
    }

    int uniformLocation(std::uint32_t program, const std::string& name) const {
        return store_.uniformLocation(program, name);
    }

    int attributeLocation(std::uint32_t program, const std::string& name) const {
        return store_.attributeLocation(program, name);
    }

private:
    void collectShaderSidecars(std::uint32_t shader) {
        if (store_.shader(shader) != nullptr)
            return;
        sourceCapture_.erase(shader);
        compileResults_.erase(shader);
        shaderLogs_.erase(shader);
    }

    Gd22081ShaderProgramStore& store_;
    Gd22081ShaderSourceCapture& sourceCapture_;
    IGd22081ShaderCompileBackend& compiler_;
    IGd22081ProgramLinkBackend& linker_;
    std::unordered_map<std::uint32_t, std::vector<std::uint32_t>> compileResults_;
    std::unordered_map<std::uint32_t, std::string> shaderLogs_;
    std::unordered_map<std::uint32_t, std::string> programLogs_;
};

} // namespace falkana::gd22081
