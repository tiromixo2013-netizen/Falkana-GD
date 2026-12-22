#pragma once

// GLES shader/program object semantics for the Geometry Dash 2.2081 import
// bridge. This is API state, not a Vulkan compiler or pipeline implementation.
#include <cstdint>
#include <functional>
#include <map>
#include <mutex>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace falkana::gd22081 {

enum class GlesShaderStage : std::uint8_t { Vertex, Fragment, Compute };

struct GlesCompileResult {
    bool success{false};
    std::string log;
};

class Gd22081GlesShaderProgramState final {
public:
    using Name = std::uint32_t;
    using CompileCallback = std::function<GlesCompileResult(GlesShaderStage, std::string_view)>;
    using LinkCallback = std::function<GlesCompileResult(
        std::string_view, std::string_view, const std::map<std::string, std::uint32_t>&)>;

    explicit Gd22081GlesShaderProgramState(CompileCallback compiler = {},
                                           LinkCallback linker = {})
        : compiler_(std::move(compiler)), linker_(std::move(linker)) {}

    Name createShader(GlesShaderStage stage) {
        std::lock_guard<std::mutex> lock(mutex_);
        const Name id = allocateName();
        if (id) shaders_.emplace(id, Shader{stage});
        return id;
    }

    bool shaderSource(Name shader, std::int32_t count,
                      const char* const* strings, const std::int32_t* lengths = nullptr) {
        if (count < 0 || (count > 0 && !strings)) return false;
        std::string joined;
        for (std::int32_t i = 0; i < count; ++i) {
            if (!strings[i]) return false;
            const auto length = lengths && lengths[i] >= 0
                ? static_cast<std::size_t>(lengths[i]) : std::char_traits<char>::length(strings[i]);
            joined.append(strings[i], length);
        }
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = shaders_.find(shader);
        if (it == shaders_.end() || it->second.deletePending) return false;
        it->second.source = std::move(joined);
        it->second.compiled = false;
        it->second.log.clear();
        return true;
    }

    bool compileShader(Name shader) {
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = shaders_.find(shader);
        if (it == shaders_.end() || it->second.deletePending) return false;
        if (it->second.source.empty()) {
            it->second.compiled = false;
            it->second.log = "Shader source is empty.";
            return true;
        }
        if (!compiler_) {
            it->second.compiled = false;
            it->second.log = "No GLES-to-SPIR-V compiler callback is installed.";
            return true;
        }
        const auto result = compiler_(it->second.stage, it->second.source);
        it->second.compiled = result.success;
        it->second.log = result.log;
        return true;
    }

    bool shaderCompileStatus(Name shader) const {
        std::lock_guard<std::mutex> lock(mutex_);
        const auto it = shaders_.find(shader);
        return it != shaders_.end() && it->second.compiled;
    }

    bool shaderDeleteStatus(Name shader) const {
        std::lock_guard<std::mutex> lock(mutex_);
        const auto it = shaders_.find(shader);
        return it != shaders_.end() && it->second.deletePending;
    }

    bool shaderStage(Name shader, GlesShaderStage& out) const {
        std::lock_guard<std::mutex> lock(mutex_);
        const auto it = shaders_.find(shader);
        if (it == shaders_.end()) return false;
        out = it->second.stage;
        return true;
    }

    std::string shaderSourceText(Name shader) const {
        std::lock_guard<std::mutex> lock(mutex_);
        const auto it = shaders_.find(shader);
        return it == shaders_.end() ? std::string{} : it->second.source;
    }

    std::string shaderInfoLog(Name shader) const {
        std::lock_guard<std::mutex> lock(mutex_);
        const auto it = shaders_.find(shader);
        return it == shaders_.end() ? "Invalid shader name." : it->second.log;
    }

    bool deleteShader(Name shader) {
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = shaders_.find(shader);
        if (it == shaders_.end()) return false;
        bool attached = false;
        for (const auto& [id, program] : programs_) {
            (void)id;
            if (program.attached.count(shader)) { attached = true; break; }
        }
        if (attached) it->second.deletePending = true;
        else shaders_.erase(it);
        return true;
    }

    Name createProgram() {
        std::lock_guard<std::mutex> lock(mutex_);
        const Name id = allocateName();
        if (id) programs_.emplace(id, Program{});
        return id;
    }

    bool attachShader(Name program, Name shader) {
        std::lock_guard<std::mutex> lock(mutex_);
        auto p = programs_.find(program);
        auto s = shaders_.find(shader);
        if (p == programs_.end() || s == shaders_.end() || s->second.deletePending || p->second.linked)
            return false;
        p->second.attached.insert(shader);
        return true;
    }

    bool detachShader(Name program, Name shader) {
        std::lock_guard<std::mutex> lock(mutex_);
        auto p = programs_.find(program);
        if (p == programs_.end() || p->second.linked || !p->second.attached.erase(shader))
            return false;
        auto s = shaders_.find(shader);
        if (s != shaders_.end() && s->second.deletePending && !isAttached(shader))
            shaders_.erase(s);
        return true;
    }

    bool bindAttributeLocation(Name program, std::uint32_t index, std::string name) {
        if (name.empty()) return false;
        std::lock_guard<std::mutex> lock(mutex_);
        auto p = programs_.find(program);
        if (p == programs_.end() || p->second.linked) return false;
        p->second.attributeBindings[std::move(name)] = index;
        return true;
    }

    bool linkProgram(Name program) {
        std::lock_guard<std::mutex> lock(mutex_);
        auto p = programs_.find(program);
        if (p == programs_.end()) return false;
        auto& state = p->second;
        state.linked = false;
        state.log.clear();
        state.uniformLocations.clear();
        state.activeUniforms.clear();
        state.nextUniformLocation = 0;

        const Shader* vertex = nullptr;
        const Shader* fragment = nullptr;
        const Shader* compute = nullptr;
        for (Name id : state.attached) {
            const auto s = shaders_.find(id);
            if (s == shaders_.end() || !s->second.compiled) {
                state.log = "All attached shaders must exist and compile successfully.";
                return true;
            }
            switch (s->second.stage) {
            case GlesShaderStage::Vertex:
                if (vertex) { state.log = "Multiple vertex shaders attached."; return true; }
                vertex = &s->second; break;
            case GlesShaderStage::Fragment:
                if (fragment) { state.log = "Multiple fragment shaders attached."; return true; }
                fragment = &s->second; break;
            case GlesShaderStage::Compute:
                if (compute) { state.log = "Multiple compute shaders attached."; return true; }
                compute = &s->second; break;
            }
        }
        if (compute ? (vertex || fragment) : (!vertex || !fragment)) {
            state.log = "Program must contain one compute shader, or one vertex and one fragment shader.";
            return true;
        }
        if (linker_) {
            const auto result = linker_(vertex ? vertex->source : std::string_view{},
                                        fragment ? fragment->source : std::string_view{},
                                        state.attributeBindings);
            state.log = result.log;
            if (!result.success) return true;
        }
        state.linked = true;
        return true;
    }

    bool programLinkStatus(Name program) const {
        std::lock_guard<std::mutex> lock(mutex_);
        const auto p = programs_.find(program);
        return p != programs_.end() && p->second.linked;
    }

    bool programDeleteStatus(Name program) const {
        std::lock_guard<std::mutex> lock(mutex_);
        const auto p = programs_.find(program);
        return p != programs_.end() && p->second.deletePending;
    }

    std::vector<Name> attachedShaders(Name program) const {
        std::lock_guard<std::mutex> lock(mutex_);
        std::vector<Name> result;
        const auto p = programs_.find(program);
        if (p == programs_.end()) return result;
        result.assign(p->second.attached.begin(), p->second.attached.end());
        return result;
    }

    std::string programInfoLog(Name program) const {
        std::lock_guard<std::mutex> lock(mutex_);
        const auto p = programs_.find(program);
        return p == programs_.end() ? "Invalid program name." : p->second.log;
    }

    // Populate only uniforms reported active by the linked SPIR-V reflection.
    // Unknown GLES uniform names correctly resolve to -1.
    bool setActiveUniforms(Name program, const std::vector<std::string>& names) {
        std::lock_guard<std::mutex> lock(mutex_);
        auto p = programs_.find(program);
        if (p == programs_.end() || !p->second.linked) return false;
        p->second.activeUniforms.clear();
        for (const auto& name : names)
            if (!name.empty()) p->second.activeUniforms.insert(name);
        p->second.uniformLocations.clear();
        p->second.nextUniformLocation = 0;
        return true;
    }

    std::int32_t getUniformLocation(Name program, std::string name) {
        if (name.empty()) return -1;
        std::lock_guard<std::mutex> lock(mutex_);
        auto p = programs_.find(program);
        if (p == programs_.end() || !p->second.linked ||
            !p->second.activeUniforms.count(name)) return -1;
        auto found = p->second.uniformLocations.find(name);
        if (found != p->second.uniformLocations.end()) return found->second;
        const auto location = p->second.nextUniformLocation++;
        p->second.uniformLocations.emplace(std::move(name), location);
        return location;
    }

    bool useProgram(Name program) {
        std::lock_guard<std::mutex> lock(mutex_);
        if (program != 0) {
            const auto p = programs_.find(program);
            if (p == programs_.end() || !p->second.linked) return false;
        }
        const Name previous = currentProgram_;
        currentProgram_ = program;
        if (previous != 0 && previous != program) {
            const auto old = programs_.find(previous);
            if (old != programs_.end() && old->second.deletePending)
                destroyProgram(previous);
        }
        return true;
    }

    Name currentProgram() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return currentProgram_;
    }

    bool deleteProgram(Name program) {
        std::lock_guard<std::mutex> lock(mutex_);
        auto p = programs_.find(program);
        if (p == programs_.end()) return false;
        if (currentProgram_ == program) {
            p->second.deletePending = true;
            return true;
        }
        destroyProgram(program);
        return true;
    }

private:
    struct Shader {
        explicit Shader(GlesShaderStage value) : stage(value) {}
        GlesShaderStage stage;
        std::string source;
        std::string log;
        bool compiled{false};
        bool deletePending{false};
    };
    struct Program {
        std::unordered_set<Name> attached;
        std::map<std::string, std::uint32_t> attributeBindings;
        std::unordered_map<std::string, std::int32_t> uniformLocations;
        std::unordered_set<std::string> activeUniforms;
        std::int32_t nextUniformLocation{0};
        std::string log;
        bool linked{false};
        bool deletePending{false};
    };

    void destroyProgram(Name program) {
        auto p = programs_.find(program);
        if (p == programs_.end()) return;
        const auto attached = p->second.attached;
        programs_.erase(p);
        for (Name shader : attached) {
            auto s = shaders_.find(shader);
            if (s != shaders_.end() && s->second.deletePending && !isAttached(shader))
                shaders_.erase(s);
        }
    }

    Name allocateName() {
        if (nextName_ == 0) return 0;
        return nextName_++;
    }
    bool isAttached(Name shader) const {
        for (const auto& [id, program] : programs_) {
            (void)id;
            if (program.attached.count(shader)) return true;
        }
        return false;
    }
    bool isAttachedExcept(Name shader, Name exceptProgram) const {
        for (const auto& [id, program] : programs_)
            if (id != exceptProgram && program.attached.count(shader)) return true;
        return false;
    }

    mutable std::mutex mutex_;
    Name nextName_{1};
    Name currentProgram_{0};
    std::unordered_map<Name, Shader> shaders_;
    std::unordered_map<Name, Program> programs_;
    CompileCallback compiler_;
    LinkCallback linker_;
};

} // namespace falkana::gd22081
