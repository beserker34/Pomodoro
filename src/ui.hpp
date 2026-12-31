#pragma once

#include "raylib.h"
#include "timer.hpp"
#include "types.hpp"

#include <string>

namespace pomodoro {

struct UIActions {
    bool togglePause = false;
    bool resetBlock = false;
    bool skipPhase = false;
    int selectPreset = -1;
    int adjustMinutes = 0;
    bool toggleTheme = false;
    bool toggleFullscreen = false;
    bool toggleLofi = false;
    bool toggleAlarmMute = false;
    bool testAlarm = false;
    bool alarmVolumeChanged = false;
    float newAlarmVolume = 0.8f;
    bool alarmVolumeCommitted = false;
    bool taskCommitted = false;
    std::string newTask;
};

struct UIStateView {
    const PomodoroTimer* timer = nullptr;
    const AppData* data = nullptr;
    DayStats todayStats{};
    bool lofiActive = false;
    bool alarmPlaying = false;
    bool alarmLoaded = false;
};

class PomodoroUI {
public:
    void init(ThemeMode initialTheme, const std::string& initialTask);
    void shutdown();

    void showToast(const std::string& message, float durationSec = 2.4f);
    void triggerCompletionPulse();
    bool isEditingTask() const { return editingTask_; }

    UIActions updateAndDraw(const UIStateView& view, float dt);

private:
    struct Palette {
        Color bg;
        Color surface;
        Color surfaceHover;
        Color border;
        Color textPrimary;
        Color textSecondary;
        Color textMuted;
        Color accent;
        Color ringTrack;
        Color success;
        Color danger;
    };

    Palette targetPalette(ThemeMode mode, Phase phase, bool paused) const;
    void loadFonts();
    void handleTaskKeyboardInput(UIActions& actions, float dt);

    Font fontRegular_{};
    Font fontBold_{};
    Font fontMono_{};
    bool customRegular_ = false;
    bool customBold_ = false;
    bool customMono_ = false;

    Palette currentPalette_{};
    bool paletteInitialized_ = false;

    float displayedRatio_ = 1.0f;
    float completionPulse_ = 0.0f;
    float animClock_ = 0.0f;

    std::string toastText_;
    float toastTimer_ = 0.0f;
    float toastDuration_ = 2.4f;

    bool editingTask_ = false;
    std::string taskBuffer_;
    float backspaceHold_ = 0.0f;
    float backspaceRepeat_ = 0.0f;

    bool draggingVolume_ = false;
};

} // namespace pomodoro
