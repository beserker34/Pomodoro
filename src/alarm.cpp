#include "alarm.hpp"
#include "embedded_assets.hpp"

#include <algorithm>
#include <filesystem>

namespace pomodoro {

std::string resolveAssetPath(const std::string& relativePath) {
    namespace fs = std::filesystem;

    const fs::path direct(relativePath);
    if (fs::exists(direct)) {
        return direct.string();
    }

    const char* appDir = GetApplicationDirectory();
    if (appDir && appDir[0] != '\0') {
        const fs::path nextToExe = fs::path(appDir) / relativePath;
        if (fs::exists(nextToExe)) {
            return nextToExe.string();
        }
        const fs::path parentOfExe = fs::path(appDir) / ".." / relativePath;
        if (fs::exists(parentOfExe)) {
            return parentOfExe.string();
        }
    }

    return relativePath;
}

bool AlarmAudio::init(float volume, bool muted) {
    volume_ = std::clamp(volume, 0.0f, 1.0f);
    muted_ = muted;

    InitAudioDevice();
    audioReady_ = IsAudioDeviceReady();
    if (!audioReady_) {
        return false;
    }

    const std::string path = resolveAssetPath("assets/alarma.mp3");
    if (FileExists(path.c_str())) {
        sound_ = LoadSound(path.c_str());
        loaded_ = (sound_.frameCount > 0);
    }

    // Fallback embebido para ejecutables portables de un solo archivo
    if (!loaded_ && assets::kAlarmaMp3Size > 0) {
        Wave wave = LoadWaveFromMemory(".mp3", assets::kAlarmaMp3, assets::kAlarmaMp3Size);
        if (wave.frameCount > 0) {
            sound_ = LoadSoundFromWave(wave);
            UnloadWave(wave);
            loaded_ = (sound_.frameCount > 0);
        }
    }

    if (loaded_) {
        SetSoundVolume(sound_, muted_ ? 0.0f : volume_);
    }
    return loaded_;
}

void AlarmAudio::shutdown() {
    if (loaded_) {
        StopSound(sound_);
        UnloadSound(sound_);
        loaded_ = false;
    }
    if (audioReady_) {
        CloseAudioDevice();
        audioReady_ = false;
    }
}

void AlarmAudio::playPhaseAlert() {
    if (!loaded_ || muted_ || volume_ <= 0.001f) {
        return;
    }
    SetSoundVolume(sound_, volume_);
    StopSound(sound_);
    PlaySound(sound_);
}

bool AlarmAudio::toggleTest() {
    if (!loaded_) {
        return false;
    }
    if (IsSoundPlaying(sound_)) {
        StopSound(sound_);
        return false;
    }
    if (muted_ || volume_ <= 0.001f) {
        return false;
    }
    SetSoundVolume(sound_, volume_);
    PlaySound(sound_);
    return true;
}

void AlarmAudio::stop() {
    if (loaded_ && IsSoundPlaying(sound_)) {
        StopSound(sound_);
    }
}

void AlarmAudio::setVolume(float volume) {
    volume_ = std::clamp(volume, 0.0f, 1.0f);
    if (loaded_) {
        SetSoundVolume(sound_, muted_ ? 0.0f : volume_);
    }
}

void AlarmAudio::setMuted(bool muted) {
    muted_ = muted;
    if (loaded_) {
        if (muted_ && IsSoundPlaying(sound_)) {
            StopSound(sound_);
        }
        SetSoundVolume(sound_, muted_ ? 0.0f : volume_);
    }
}

bool AlarmAudio::isPlaying() const {
    return loaded_ && IsSoundPlaying(sound_);
}

} // namespace pomodoro
