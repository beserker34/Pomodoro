#pragma once

#include "types.hpp"
#include <chrono>

namespace pomodoro {

struct TimerEvent {
    bool phaseCompleted = false;
    Phase completedPhase = Phase::Focus;
    int completedMinutes = 0;
};

class PomodoroTimer {
public:
    PomodoroTimer();

    void init(int presetIndex);
    TimerEvent update();

    void togglePause();
    void setPaused(bool paused);
    void resetBlock();
    void skipPhase();
    void selectPreset(int presetIndex);
    int adjustMinutes(int deltaMinutes);

    Phase phase() const { return phase_; }
    bool isPaused() const { return paused_; }
    int presetIndex() const { return presetIndex_; }
    const Preset& currentPreset() const { return kPresets[presetIndex_]; }

    double remainingSeconds() const { return remainingSeconds_; }
    double totalSeconds() const { return totalSeconds_; }
    float remainingRatio() const;
    int displayMinutes() const;
    int displaySeconds() const;
    int sessionCycles() const { return sessionCycles_; }

private:
    Phase phase_ = Phase::Focus;
    bool paused_ = false;
    int presetIndex_ = 0;
    double totalSeconds_ = 90.0 * 60.0;
    double remainingSeconds_ = 90.0 * 60.0;
    int sessionCycles_ = 0;
    std::chrono::steady_clock::time_point lastTick_;
};

} // namespace pomodoro
