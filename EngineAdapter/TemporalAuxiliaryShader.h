#pragma once

#include <array>
#include <cstdint>
#include <unordered_map>

#include "axmol/2d/Sprite.h"
#include "axmol/math/Mat4.h"
#include "axmol/renderer/ProgramManager.h"
#include "axmol/rhi/ProgramState.h"

namespace falkana::engine {

// Per-object ProgramState cache: each sprite owns an independent uniform block,
// preventing queued draw commands from observing another object's matrices.
class TemporalAuxiliaryShader {
public:
    TemporalAuxiliaryShader() = default;
    ~TemporalAuxiliaryShader();

    TemporalAuxiliaryShader(const TemporalAuxiliaryShader&) = delete;
    TemporalAuxiliaryShader& operator=(const TemporalAuxiliaryShader&) = delete;

    bool initialize();
    bool apply(ax::Sprite* sprite,
               std::uint64_t stableObjectId,
               const ax::Mat4& currentMvp,
               const ax::Mat4& previousMvp,
               const ax::Mat4& modelView,
               bool historyValid,
               bool depthOutput,
               float maxAbsNdc = 2.0f,
               float nearPlane = 0.1f,
               float farPlane = 1000.0f,
               float alphaThreshold = 0.01f);
    // Auxiliary motion/depth outputs encode data in RGBA; blending must be
    // disabled while those values are written, then restored before normal draw.
    void restoreBlendFuncs();
    void forgetObject(std::uint64_t stableObjectId);
    void clear();

    bool ready() const noexcept { return _templateState != nullptr; }

private:
    ax::rhi::ProgramState* stateFor(std::uint64_t stableObjectId, bool depthOutput);

    ax::rhi::ProgramState* _templateState{nullptr};
    ax::rhi::UniformLocation _currentMvp;
    ax::rhi::UniformLocation _previousMvp;
    ax::rhi::UniformLocation _modelView;
    ax::rhi::UniformLocation _historyValid;
    ax::rhi::UniformLocation _outputMode;
    ax::rhi::UniformLocation _maxAbsNdc;
    ax::rhi::UniformLocation _nearPlane;
    ax::rhi::UniformLocation _farPlane;
    ax::rhi::UniformLocation _alphaThreshold;
    struct BlendRestore {
        ax::Sprite* sprite{nullptr};
        ax::BlendFunc blend{};
    };
    // Motion and depth draws are queued in the same frame; each needs an
    // immutable, distinct ProgramState so later uniform writes cannot alter
    // an earlier queued draw command. Packed RGBA data also requires no blending.
    std::unordered_map<std::uint64_t, std::array<ax::rhi::ProgramState*, 2>> _objectStates;
    std::unordered_map<std::uint64_t, BlendRestore> _blendRestore;
};

} // namespace falkana::engine
