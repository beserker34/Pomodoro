#pragma once

#include <array>
#include <map>
#include <string>

namespace pomodoro {

enum class Phase {
    Focus,
    Break
};

enum class ThemeMode {
    Dark,
    Light
};

struct Preset {
    const char* id;
    const char* label;
    const char* subtitle;
    int focusMinutes;
    int breakMinutes;
};

constexpr std::array<Preset, 3> kPresets = {{
    {"90/20", "90 / 20", "Ultradiano", 90, 20},
    {"50/10", "50 / 10", "Profundo",   50, 10},
    {"25/5",  "25 / 5",  "Clásico",    25,  5},
}};

struct DayStats {
    int cycles = 0;
    int focusMinutes = 0;
};

struct AppData {
    ThemeMode theme = ThemeMode::Dark;
    int presetIndex = 0;
    float alarmVolume = 0.8f;
    bool alarmMuted = false;
    std::string currentTask;
    int totalCycles = 0;
    int totalFocusMinutes = 0;
    std::map<std::string, DayStats> dailyHistory;

    DayStats& statsForDay(const std::string& dateKey) {
        return dailyHistory[dateKey];
    }

    DayStats getStatsForDay(const std::string& dateKey) const {
        auto it = dailyHistory.find(dateKey);
        if (it != dailyHistory.end()) {
            return it->second;
        }
        return DayStats{};
    }
};

} // namespace pomodoro
