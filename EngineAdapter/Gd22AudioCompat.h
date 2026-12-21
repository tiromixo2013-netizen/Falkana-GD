#pragma once

#include "axmol/audio/AudioEngine.h"

#include <string_view>
#include <unordered_set>

namespace falkana::engine {

// Axmol AudioEngine bridge for converted Geometry Dash sound/music call sites.
// Paths are passed through unchanged; callers must resolve the original asset path.
class Gd22AudioCompat final {
public:
    using AudioId = ax::AudioId;

    Gd22AudioCompat() = default;
    ~Gd22AudioCompat();

    Gd22AudioCompat(const Gd22AudioCompat&) = delete;
    Gd22AudioCompat& operator=(const Gd22AudioCompat&) = delete;

    AudioId playEffect(std::string_view path, bool loop = false,
                       float volume = 1.0f, float pitch = 1.0f,
                       float pan = 0.0f);
    bool stopEffect(AudioId id);
    void stopAllEffects();
    void pauseAllEffects();
    void resumeAllEffects();
    bool setEffectVolume(AudioId id, float volume);
    bool setEffectPitch(AudioId id, float pitch);
    bool setEffectPan(AudioId id, float pan);

    AudioId playMusic(std::string_view path, bool loop = true, float volume = 1.0f);
    bool stopMusic();
    bool pauseMusic();
    bool resumeMusic();
    bool setMusicVolume(float volume);
    AudioId musicId() const noexcept { return _musicId; }

    void stopAll();

private:
    static bool validVolume(float volume) noexcept;
    void pruneFinishedEffects();

    std::unordered_set<AudioId> _effectIds;
    AudioId _musicId{ax::AudioEngine::INVALID_AUDIO_ID};
};

} // namespace falkana::engine
