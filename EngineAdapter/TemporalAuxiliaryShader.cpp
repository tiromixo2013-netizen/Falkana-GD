#include "TemporalAuxiliaryShader.h"

namespace falkana::engine {

TemporalAuxiliaryShader::~TemporalAuxiliaryShader() {
    clear();
}

bool TemporalAuxiliaryShader::initialize() {
    if (_templateState)
        return true;

    auto* program = ax::ProgramManager::getInstance()->loadProgram(
        "custom/falkana_temporal_vs", "custom/falkana_temporal_fs",
        ax::VertexLayoutKind::Sprite2D, ax::ProgramManager::LoadPolicy::Optional);
    if (!program)
        return false;

    _templateState = new ax::rhi::ProgramState(program);
    _currentMvp = _templateState->getUniformLocation("u_CurrentMVP");
    _previousMvp = _templateState->getUniformLocation("u_PreviousMVP");
    _modelView = _templateState->getUniformLocation("u_ModelView");
    _historyValid = _templateState->getUniformLocation("u_HistoryValid");
    _outputMode = _templateState->getUniformLocation("u_OutputMode");
    _maxAbsNdc = _templateState->getUniformLocation("u_MaxAbsNdc");
    _nearPlane = _templateState->getUniformLocation("u_NearPlane");
    _farPlane = _templateState->getUniformLocation("u_FarPlane");
    _alphaThreshold = _templateState->getUniformLocation("u_AlphaThreshold");

    if (!_currentMvp || !_previousMvp || !_modelView || !_historyValid ||
        !_outputMode || !_maxAbsNdc || !_nearPlane || !_farPlane || !_alphaThreshold) {
        AX_SAFE_RELEASE_NULL(_templateState);
        return false;
    }
    return true;
}

ax::rhi::ProgramState* TemporalAuxiliaryShader::stateFor(std::uint64_t stableObjectId,
                                                          bool depthOutput) {
    if (stableObjectId == 0 || !_templateState)
        return nullptr;

    auto& states = _objectStates[stableObjectId];
    const std::size_t modeIndex = depthOutput ? 1u : 0u;
    if (states[modeIndex])
        return states[modeIndex];

    auto* state = _templateState->clone();
    if (!state)
        return nullptr;
    states[modeIndex] = state;
    return state;
}

bool TemporalAuxiliaryShader::apply(ax::Sprite* sprite,
                                    std::uint64_t stableObjectId,
                                    const ax::Mat4& currentMvp,
                                    const ax::Mat4& previousMvp,
                                    const ax::Mat4& modelView,
                                    bool historyValid,
                                    bool depthOutput,
                                    float maxAbsNdc,
                                    float nearPlane,
                                    float farPlane,
                                    float alphaThreshold) {
    if (!sprite || !initialize() || maxAbsNdc <= 0.0f ||
        nearPlane < 0.0f || farPlane <= nearPlane ||
        alphaThreshold < 0.0f || alphaThreshold > 1.0f)
        return false;

    auto* state = stateFor(stableObjectId, depthOutput);
    if (!state)
        return false;

    const float history = historyValid ? 1.0f : 0.0f;
    const float mode = depthOutput ? 1.0f : 0.0f;
    state->setUniform(_currentMvp, &currentMvp, sizeof(currentMvp));
    state->setUniform(_previousMvp, &previousMvp, sizeof(previousMvp));
    state->setUniform(_modelView, &modelView, sizeof(modelView));
    state->setUniform(_historyValid, &history, sizeof(history));
    state->setUniform(_outputMode, &mode, sizeof(mode));
    state->setUniform(_maxAbsNdc, &maxAbsNdc, sizeof(maxAbsNdc));
    state->setUniform(_nearPlane, &nearPlane, sizeof(nearPlane));
    state->setUniform(_farPlane, &farPlane, sizeof(farPlane));
    state->setUniform(_alphaThreshold, &alphaThreshold, sizeof(alphaThreshold));

    if (sprite->getProgramState() != state && !sprite->setProgramState(state, false))
        return false;

    if (_blendRestore.find(stableObjectId) == _blendRestore.end()) {
        _blendRestore.emplace(stableObjectId,
                              BlendRestore{sprite, sprite->getBlendFunc()});
    }
    sprite->setBlendFunc(ax::BlendFunc::DISABLE);
    return true;
}

void TemporalAuxiliaryShader::restoreBlendFuncs() {
    for (auto& entry : _blendRestore) {
        if (entry.second.sprite)
            entry.second.sprite->setBlendFunc(entry.second.blend);
    }
    _blendRestore.clear();
}

void TemporalAuxiliaryShader::forgetObject(std::uint64_t stableObjectId) {
    auto it = _objectStates.find(stableObjectId);
    if (it != _objectStates.end()) {
        for (auto* state : it->second) {
            if (state)
                state->release();
        }
        _objectStates.erase(it);
    }
    _blendRestore.erase(stableObjectId);
}

void TemporalAuxiliaryShader::clear() {
    restoreBlendFuncs();
    for (auto& entry : _objectStates) {
        for (auto* state : entry.second) {
            if (state)
                state->release();
        }
    }
    _objectStates.clear();
    AX_SAFE_RELEASE_NULL(_templateState);
}

} // namespace falkana::engine
