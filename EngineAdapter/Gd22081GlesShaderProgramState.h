#pragma once

// GLES shader/program object semantics for the Geometry Dash 2.2081 import
// bridge. This is API state, not a Vulkan compiler or pipeline implementation.
#include <cstdint>
#include <exception>
#include <functional>
#include <map>
#include <mutex>
#include <memory>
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
    // Type-erased immutable compiler output (e.g. SPIR-V + AXSLC archive).
    // Kept alive with the GLES shader object for the later program-link step.
    std::shared_ptr<void> artifact;
};

class Gd22081GlesShaderProgramState final {
public:
    using Name = std::uint32_t;
    using CompileCallback = std::function<GlesCompileResult(GlesShaderStage, std::string_view)>;
    using LinkCallback = std::function<GlesCompileResult(
        std::string_view, std::string_view,
        const std::shared_ptr<void>&, const std::shared_ptr<void>&,
        const std::map<std::string, std::uint32_t>&)>;

    explicit Gd22081GlesShaderProgramState(CompileCallback compiler = {},
                                           LinkCallback linker = {})
        : compiler_(std::move(compiler)), linker_(std::move(linker)) {}

    Name createShader(GlesShaderStage stage) {
        std::lock_guard<std::mutex> lock(mutex_);
        const Name id = allocateName(nextShaderName_);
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
        it->second.artifact.reset();
        it->second.log.clear();
        ++it->second.revision;
        return true;
    }

    bool compileShader(Name shader) {
        GlesShaderStage stage{};
        std::string source;
        std::uint64_t revision = 0;
        {
            std::lock_guard<std::mutex> lock(mutex_);
            auto it = shaders_.find(shader);
            if (it == shaders_.end() || it->second.deletePending) return false;
            if (it->second.source.empty()) {
                it->second.compiled = false;
                it->second.log = "Shader source is empty.";
                ++it->second.revision;
                return true;
            }
            if (!compiler_) {
                it->second.compiled = false;
                it->second.log = "No GLES-to-SPIR-V compiler callback is installed.";
                ++it->second.revision;
                return true;
            }
            it->second.compiled = false;
            it->second.artifact.reset();
            ++it->second.revision;
            stage = it->second.stage;
            source = it->second.source;
            revision = it->second.revision;
        }

        // Compiler callbacks can be expensive and may call back into this
        // state object. Never invoke external code while holding mutex_.
        GlesCompileResult result{};
        try {
            result = compiler_(stage, source);
        } catch (const std::exception& error) {
            result = {false, std::string("Shader compiler callback threw: ") + error.what()};
        } catch (...) {
            result = {false, "Shader compiler callback threw an unknown exception."};
        }
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = shaders_.find(shader);
        if (it == shaders_.end() || it->second.deletePending ||
            it->second.revision != revision)
            return true; // A newer source/delete operation superseded this result.
        it->second.compiled = result.success;
        it->second.artifact = result.success ? std::move(result.artifact) : nullptr;
        it->second.log = result.log;
        ++it->second.revision;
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

    // Returns a shared snapshot so a linker can safely retain compiled output
    // after releasing the object-state mutex. The payload type is owned by the
    // compiler integration and must be cast only by that integration.
    std::shared_ptr<void> shaderCompiledArtifact(Name shader) const {
        std::lock_guard<std::mutex> lock(mutex_);
        const auto it = shaders_.find(shader);
        return it == shaders_.end() || !it->second.compiled ? nullptr : it->second.artifact;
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
        if (attached) {
            it->second.deletePending = true;
            ++it->second.revision;
        } else {
            shaders_.erase(it);
        }
        return true;
    }

    Name createProgram() {
        std::lock_guard<std::mutex> lock(mutex_);
        const Name id = allocateName(nextProgramName_);
        if (id) programs_.emplace(id, Program{});
        return id;
    }

    bool attachShader(Name program, Name shader) {
        std::lock_guard<std::mutex> lock(mutex_);
        auto p = programs_.find(program);
        auto s = shaders_.find(shader);
        if (p == programs_.end() || s == shaders_.end() || s->second.deletePending)
            return false;
        if (!p->second.attached.insert(shader).second) return false;
        ++p->second.revision;
        return true;
    }

    bool detachShader(Name program, Name shader) {
        std::lock_guard<std::mutex> lock(mutex_);
        auto p = programs_.find(program);
        if (p == programs_.end() || !p->second.attached.erase(shader))
            return false;
        auto s = shaders_.find(shader);
        ++p->second.revision;
        if (s != shaders_.end() && s->second.deletePending && !isAttached(shader))
            shaders_.erase(s);
        return true;
    }

    bool bindAttributeLocation(Name program, std::uint32_t index, std::string name) {
        if (name.empty()) return false;
        std::lock_guard<std::mutex> lock(mutex_);
        auto p = programs_.find(program);
        if (p == programs_.end()) return false;
        p->second.attributeBindings[std::move(name)] = index;
        ++p->second.revision;
        return true;
    }

    bool linkProgram(Name program) {
        std::string vertexSource;
        std::string fragmentSource;
        std::shared_ptr<void> vertexArtifact;
        std::shared_ptr<void> fragmentArtifact;
        std::map<std::string, std::uint32_t> attributeBindings;
        std::vector<std::pair<Name, std::uint64_t>> shaderRevisions;
        std::uint64_t programRevision = 0;
        {
            std::lock_guard<std::mutex> lock(mutex_);
            auto p = programs_.find(program);
            if (p == programs_.end()) return false;
            auto& state = p->second;
            ++state.revision; // Supersede any older in-flight link operation.
            state.linked = false;
            state.artifact.reset();
            state.log.clear();
            state.uniformLocations.clear();
            state.activeUniforms.clear();
            state.nextUniformLocation = 0;
            programRevision = state.revision;
            attributeBindings = state.attributeBindings;

            bool hasVertex = false;
            bool hasFragment = false;
            bool hasCompute = false;
            for (Name id : state.attached) {
                const auto shader = shaders_.find(id);
                if (shader == shaders_.end() || !shader->second.compiled) {
                    state.log = "All attached shaders must exist and compile successfully.";
                    return true;
                }
                shaderRevisions.emplace_back(id, shader->second.revision);
                switch (shader->second.stage) {
                case GlesShaderStage::Vertex:
                    if (hasVertex) { state.log = "Multiple vertex shaders attached."; return true; }
                    hasVertex = true;
                    vertexSource = shader->second.source;
                    vertexArtifact = shader->second.artifact;
                    break;
                case GlesShaderStage::Fragment:
                    if (hasFragment) { state.log = "Multiple fragment shaders attached."; return true; }
                    hasFragment = true;
                    fragmentSource = shader->second.source;
                    fragmentArtifact = shader->second.artifact;
                    break;
                case GlesShaderStage::Compute:
                    hasCompute = true;
                    break;
                }
            }
            if (hasCompute || !hasVertex || !hasFragment) {
                state.log = hasCompute
                    ? "Compute programs are not supported by the GLES 2.0 graphics linker."
                    : "Program must contain one vertex and one fragment shader.";
                return true;
            }
            if (!linker_) {
                state.log = "No GLES program linker callback is installed.";
                return true;
            }
        }

        // Linking performs compilation/reflection and must not hold the
        // shared object-state mutex. Inputs are immutable snapshots.
        GlesCompileResult result{};
        try {
            result = linker_(vertexSource, fragmentSource,
                             vertexArtifact, fragmentArtifact, attributeBindings);
        } catch (const std::exception& error) {
            result = {false, std::string("Program linker callback threw: ") + error.what()};
        } catch (...) {
            result = {false, "Program linker callback threw an unknown exception."};
        }
        std::lock_guard<std::mutex> lock(mutex_);
        auto p = programs_.find(program);
        if (p == programs_.end() || p->second.revision != programRevision)
            return true; // Attachments or bindings changed while linking.
        for (const auto& [shaderName, revision] : shaderRevisions) {
            const auto shader = shaders_.find(shaderName);
            if (shader == shaders_.end() || shader->second.deletePending ||
                !shader->second.compiled || shader->second.revision != revision) {
                p->second.log = "Shader state changed while the program was linking; retry link.";
                return true;
            }
        }
        p->second.log = result.log;
        p->second.linked = result.success;
        p->second.artifact = result.success ? std::move(result.artifact) : nullptr;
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

    // Retained Axmol ProgramState created by the successful Vulkan linker.
    // Consumers must cast only to the concrete type installed by the engine adapter.
    std::shared_ptr<void> linkedProgramArtifact(Name program) const {
        std::lock_guard<std::mutex> lock(mutex_);
        const auto p = programs_.find(program);
        return p == programs_.end() || !p->second.linked ? nullptr : p->second.artifact;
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
        std::shared_ptr<void> artifact;
        bool compiled{false};
        bool deletePending{false};
        std::uint64_t revision{0};
    };
    struct Program {
        std::unordered_set<Name> attached;
        std::map<std::string, std::uint32_t> attributeBindings;
        std::unordered_map<std::string, std::int32_t> uniformLocations;
        std::unordered_set<std::string> activeUniforms;
        std::int32_t nextUniformLocation{0};
        std::string log;
        std::shared_ptr<void> artifact;
        bool linked{false};
        bool deletePending{false};
        std::uint64_t revision{0};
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

    static Name allocateName(Name& nextName) {
        if (nextName == 0) return 0;
        return nextName++;
    }
    bool isAttached(Name shader) const {
        for (const auto& [id, program] : programs_) {
            (void)id;
            if (program.attached.count(shader)) return true;
        }
        return false;
    }
    mutable std::mutex mutex_;
    Name nextShaderName_{1};
    Name nextProgramName_{1};
    Name currentProgram_{0};
    std::unordered_map<Name, Shader> shaders_;
    std::unordered_map<Name, Program> programs_;
    CompileCallback compiler_;
    LinkCallback linker_;
};

} // namespace falkana::gd22081
