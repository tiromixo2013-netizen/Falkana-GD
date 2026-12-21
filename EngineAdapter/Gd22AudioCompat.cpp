#include "Gd22AudioCompat.h"

#include <cmath>
#include <string>

namespace falkana::engine {
namespace {
std::string normalizeAssetPath(std::string_view path) {
    constexpr std::string_view prefix{"assets/"};
    if (path.starts_with(prefix))
        path.remove_prefix(prefix.size());
    return std::string(path);
}
} // namespace

Gd22AudioCompat::~Gd22AudioCompat() {
    stopAll();
}

bool Gd22AudioCompat::validVolume(float volume) noexcept {
    return std::isfinite(volume) && volume >= 0.0f && volume <= 1.0f;
}

void Gd22AudioCompat::pruneFinishedEffects() {
    for (auto it = _effectIds.begin(); it != _effectIds.end();) {
        if (ax::AudioEngine::getState(*it) == ax::AudioEngine::AudioState::ERROR)
            it = _effectIds.erase(it);
        else
            ++it;
    }
}

Gd22AudioCompat::AudioId Gd22AudioCompat::playEffect(
    std::string_view path, bool loop, float volume, float pitch, float pan) {
    if (path.empty() || !validVolume(volume) || !std::isfinite(pitch) ||
        pitch < 0.5f || pitch > 2.0f || !std::isfinite(pan) || pan < -1.0f || pan > 1.0f)
        return ax::AudioEngine::INVALID_AUDIO_ID;

    pruneFinishedEffects();
    const auto id = ax::AudioEngine::play2d(normalizeAssetPath(path), loop, volume);
    if (id == ax::AudioEngine::INVALID_AUDIO_ID)
        return id;

    ax::AudioEngine::setPitch(id, pitch);
    ax::AudioEngine::setPan(id, pan);
    _effectIds.insert(id);
    return id;
}

bool Gd22AudioCompat::stopEffect(AudioId id) {
    const auto it = _effectIds.find(id);
    if (it == _effectIds.end())
        return false;
    ax::AudioEngine::stop(id);
    _effectIds.erase(it);
    return true;
}

void Gd22AudioCompat::stopAllEffects() {
    for (const auto id : _effectIds)
        ax::AudioEngine::stop(id);
    _effectIds.clear();
}

void Gd22AudioCompat::pauseAllEffects() {
    pruneFinishedEffects();
    for (const auto id : _effectIds)
        ax::AudioEngine::pause(id);
}

void Gd22AudioCompat::resumeAllEffects() {
    pruneFinishedEffects();
    for (const auto id : _effectIds)
        ax::AudioEngine::resume(id);
}

bool Gd22AudioCompat::setEffectVolume(AudioId id, float volume) {
    if (_effectIds.find(id) == _effectIds.end() || !validVolume(volume))
        return false;
    ax::AudioEngine::setVolume(id, volume);
    return true;
}

bool Gd22AudioCompat::setEffectPitch(AudioId id, float pitch) {
    if (_effectIds.find(id) == _effectIds.end() || !std::isfinite(pitch) ||
        pitch < 0.5f || pitch > 2.0f)
        return false;
    ax::AudioEngine::setPitch(id, pitch);
    return true;
}

bool Gd22AudioCompat::setEffectPan(AudioId id, float pan) {
    if (_effectIds.find(id) == _effectIds.end() || !std::isfinite(pan) ||
        pan < -1.0f || pan > 1.0f)
        return false;
    ax::AudioEngine::setPan(id, pan);
    return true;
}

Gd22AudioCompat::AudioId Gd22AudioCompat::playMusic(
    std::string_view path, bool loop, float volume) {
    if (path.empty() || !validVolume(volume))
        return ax::AudioEngine::INVALID_AUDIO_ID;
    stopMusic();
    _musicId = ax::AudioEngine::play2d(normalizeAssetPath(path), loop, volume);
    return _musicId;
}

bool Gd22AudioCompat::stopMusic() {
    if (_musicId == ax::AudioEngine::INVALID_AUDIO_ID)
        return false;
    if (ax::AudioEngine::getState(_musicId) != ax::AudioEngine::AudioState::ERROR)
        ax::AudioEngine::stop(_musicId);
    _musicId = ax::AudioEngine::INVALID_AUDIO_ID;
    return true;
}

bool Gd22AudioCompat::pauseMusic() {
    if (_musicId == ax::AudioEngine::INVALID_AUDIO_ID ||
        ax::AudioEngine::getState(_musicId) == ax::AudioEngine::AudioState::ERROR)
        return false;
    ax::AudioEngine::pause(_musicId);
    return true;
}

bool Gd22AudioCompat::resumeMusic() {
    if (_musicId == ax::AudioEngine::INVALID_AUDIO_ID ||
        ax::AudioEngine::getState(_musicId) == ax::AudioEngine::AudioState::ERROR)
        return false;
    ax::AudioEngine::resume(_musicId);
    return true;
}

bool Gd22AudioCompat::setMusicVolume(float volume) {
    if (_musicId == ax::AudioEngine::INVALID_AUDIO_ID || !validVolume(volume) ||
        ax::AudioEngine::getState(_musicId) == ax::AudioEngine::AudioState::ERROR)
        return false;
    ax::AudioEngine::setVolume(_musicId, volume);
    return true;
}

void Gd22AudioCompat::stopAll() {
    stopAllEffects();
    stopMusic();
}

} // namespace falkana::engine
