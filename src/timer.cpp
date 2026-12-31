#include "timer.hpp"

#include <algorithm>
#include <cmath>

namespace pomodoro {

namespace {
constexpr double kMinBlockSeconds = 60.0;
constexpr double kMaxBlockSeconds = 180.0 * 60.0;
} // namespace

PomodoroTimer::PomodoroTimer()
    : lastTick_(std::chrono::steady_clock::now()) {
    init(0);
}

void PomodoroTimer::init(int presetIndex) {
    presetIndex_ = std::clamp(presetIndex, 0, static_cast<int>(kPresets.size()) - 1);
    phase_ = Phase::Focus;
    paused_ = false;
    totalSeconds_ = static_cast<double>(kPresets[presetIndex_].focusMinutes) * 60.0;
    remainingSeconds_ = totalSeconds_;
    lastTick_ = std::chrono::steady_clock::now();
}

TimerEvent PomodoroTimer::update() {
    TimerEvent ev{};
    const auto now = std::chrono::steady_clock::now();
    const double elapsed = std::chrono::duration<double>(now - lastTick_).count();
    lastTick_ = now;

    if (paused_ || elapsed <= 0.0) {
        return ev;
    }

    remainingSeconds_ -= elapsed;

    if (remainingSeconds_ <= 0.0) {
        ev.phaseCompleted = true;
        ev.completedPhase = phase_;
        ev.completedMinutes = std::max(1, static_cast<int>(std::lround(totalSeconds_ / 60.0)));

        if (phase_ == Phase::Focus) {
            sessionCycles_++;
            phase_ = Phase::Break;
            totalSeconds_ = static_cast<double>(kPresets[presetIndex_].breakMinutes) * 60.0;
        } else {
            phase_ = Phase::Focus;
            totalSeconds_ = static_cast<double>(kPresets[presetIndex_].focusMinutes) * 60.0;
        }
        remainingSeconds_ = totalSeconds_;
    }

    return ev;
}

void PomodoroTimer::togglePause() {
    paused_ = !paused_;
    lastTick_ = std::chrono::steady_clock::now();
}

void PomodoroTimer::setPaused(bool paused) {
    paused_ = paused;
    lastTick_ = std::chrono::steady_clock::now();
}

void PomodoroTimer::resetBlock() {
    const auto& preset = kPresets[presetIndex_];
    totalSeconds_ = static_cast<double>(phase_ == Phase::Focus ? preset.focusMinutes : preset.breakMinutes) * 60.0;
    remainingSeconds_ = totalSeconds_;
    lastTick_ = std::chrono::steady_clock::now();
}

void PomodoroTimer::skipPhase() {
    // Cambiar de fase manualmente NO cuenta como ciclo completado.
    if (phase_ == Phase::Focus) {
        phase_ = Phase::Break;
        totalSeconds_ = static_cast<double>(kPresets[presetIndex_].breakMinutes) * 60.0;
    } else {
        phase_ = Phase::Focus;
        totalSeconds_ = static_cast<double>(kPresets[presetIndex_].focusMinutes) * 60.0;
    }
    remainingSeconds_ = totalSeconds_;
    lastTick_ = std::chrono::steady_clock::now();
}

void PomodoroTimer::selectPreset(int presetIndex) {
    const int clamped = std::clamp(presetIndex, 0, static_cast<int>(kPresets.size()) - 1);
    presetIndex_ = clamped;
    phase_ = Phase::Focus;
    totalSeconds_ = static_cast<double>(kPresets[presetIndex_].focusMinutes) * 60.0;
    remainingSeconds_ = totalSeconds_;
    lastTick_ = std::chrono::steady_clock::now();
}

int PomodoroTimer::adjustMinutes(int deltaMinutes) {
    if (deltaMinutes == 0) {
        return 0;
    }

    const double requested = remainingSeconds_ + static_cast<double>(deltaMinutes) * 60.0;
    const double clampedRem = std::clamp(requested, kMinBlockSeconds, kMaxBlockSeconds);
    const double appliedDiff = clampedRem - remainingSeconds_;

    remainingSeconds_ = clampedRem;
    totalSeconds_ = std::clamp(totalSeconds_ + appliedDiff, remainingSeconds_, kMaxBlockSeconds);
    lastTick_ = std::chrono::steady_clock::now();

    return static_cast<int>(std::lround(appliedDiff / 60.0));
}

float PomodoroTimer::remainingRatio() const {
    if (totalSeconds_ <= 0.0) {
        return 0.0f;
    }
    const double ratio = remainingSeconds_ / totalSeconds_;
    return static_cast<float>(std::clamp(ratio, 0.0, 1.0));
}

int PomodoroTimer::displayMinutes() const {
    const int totalSec = std::max(0, static_cast<int>(std::ceil(remainingSeconds_ - 1e-6)));
    return totalSec / 60;
}

int PomodoroTimer::displaySeconds() const {
    const int totalSec = std::max(0, static_cast<int>(std::ceil(remainingSeconds_ - 1e-6)));
    return totalSec % 60;
}

} // namespace pomodoro
