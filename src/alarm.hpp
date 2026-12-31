#pragma once

#include "raylib.h"
#include <string>

namespace pomodoro {

std::string resolveAssetPath(const std::string& relativePath);

class AlarmAudio {
public:
    bool init(float volume, bool muted);
    void shutdown();

    void playPhaseAlert();
    bool toggleTest();
    void stop();

    void setVolume(float volume);
    float volume() const { return volume_; }

    void setMuted(bool muted);
    bool isMuted() const { return muted_; }
    bool isLoaded() const { return loaded_; }
    bool isPlaying() const;

private:
    Sound sound_{};
    bool audioReady_ = false;
    bool loaded_ = false;
    float volume_ = 0.8f;
    bool muted_ = false;
};

} // namespace pomodoro
