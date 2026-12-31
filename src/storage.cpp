#include "storage.hpp"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <sstream>

namespace pomodoro {

namespace {

std::string sanitizeSingleLine(const std::string& input) {
    std::string out;
    out.reserve(input.size());
    for (char c : input) {
        if (c == '\r' || c == '\n') {
            out.push_back(' ');
        } else {
            out.push_back(c);
        }
    }
    return out;
}

std::string trim(const std::string& s) {
    const size_t start = s.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) {
        return "";
    }
    const size_t end = s.find_last_not_of(" \t\r\n");
    return s.substr(start, end - start + 1);
}

} // namespace

std::string getTodayDateKey() {
    const std::time_t now = std::time(nullptr);
    std::tm localTm{};
#ifdef _WIN32
    localtime_s(&localTm, &now);
#else
    localtime_r(&now, &localTm);
#endif
    char buf[32];
    if (std::strftime(buf, sizeof(buf), "%Y-%m-%d", &localTm) == 0) {
        return "1970-01-01";
    }
    return std::string(buf);
}

std::string getDataFilePath() {
    namespace fs = std::filesystem;
    fs::path baseDir;

#ifdef _WIN32
    if (const char* appData = std::getenv("APPDATA"); appData && appData[0] != '\0') {
        baseDir = fs::path(appData) / "mi-pomodoro";
    } else if (const char* userProfile = std::getenv("USERPROFILE"); userProfile && userProfile[0] != '\0') {
        baseDir = fs::path(userProfile) / ".mi-pomodoro";
    } else {
        baseDir = fs::current_path();
    }
#else
    if (const char* xdg = std::getenv("XDG_CONFIG_HOME"); xdg && xdg[0] != '\0') {
        baseDir = fs::path(xdg) / "mi-pomodoro";
    } else if (const char* home = std::getenv("HOME"); home && home[0] != '\0') {
        baseDir = fs::path(home) / ".config" / "mi-pomodoro";
    } else {
        baseDir = fs::current_path();
    }
#endif

    std::error_code ec;
    fs::create_directories(baseDir, ec);
    return (baseDir / "data.cfg").string();
}

bool loadAppData(AppData& data) {
    const std::string path = getDataFilePath();
    std::ifstream file(path);
    if (!file.is_open()) {
        return false;
    }

    std::string line;
    while (std::getline(file, line)) {
        const std::string cleaned = trim(line);
        if (cleaned.empty() || cleaned[0] == '#') {
            continue;
        }
        const size_t eq = cleaned.find('=');
        if (eq == std::string::npos) {
            continue;
        }
        const std::string key = trim(cleaned.substr(0, eq));
        const std::string val = cleaned.substr(eq + 1);

        try {
            if (key == "theme") {
                data.theme = (val == "light") ? ThemeMode::Light : ThemeMode::Dark;
            } else if (key == "preset") {
                data.presetIndex = std::clamp(std::stoi(val), 0, static_cast<int>(kPresets.size()) - 1);
            } else if (key == "alarm_volume") {
                data.alarmVolume = std::clamp(std::stof(val), 0.0f, 1.0f);
            } else if (key == "alarm_muted") {
                data.alarmMuted = (val == "1" || val == "true");
            } else if (key == "current_task") {
                data.currentTask = sanitizeSingleLine(val);
            } else if (key == "total_cycles") {
                data.totalCycles = std::max(0, std::stoi(val));
            } else if (key == "total_focus_minutes") {
                data.totalFocusMinutes = std::max(0, std::stoi(val));
            } else if (key.rfind("day_", 0) == 0 && key.size() == 14) {
                const std::string dateKey = key.substr(4);
                const size_t comma = val.find(',');
                if (comma != std::string::npos) {
                    DayStats ds;
                    ds.cycles = std::max(0, std::stoi(val.substr(0, comma)));
                    ds.focusMinutes = std::max(0, std::stoi(val.substr(comma + 1)));
                    data.dailyHistory[dateKey] = ds;
                }
            }
        } catch (...) {
            // Ignora líneas malformadas sin romper la carga.
        }
    }

    return true;
}

bool saveAppData(const AppData& data) {
    const std::string path = getDataFilePath();
    std::ofstream file(path, std::ios::trunc);
    if (!file.is_open()) {
        return false;
    }

    file << "# Mi Pomodoro - Configuración y estadísticas\n";
    file << "theme=" << (data.theme == ThemeMode::Light ? "light" : "dark") << "\n";
    file << "preset=" << data.presetIndex << "\n";
    file << "alarm_volume=" << data.alarmVolume << "\n";
    file << "alarm_muted=" << (data.alarmMuted ? 1 : 0) << "\n";
    file << "current_task=" << sanitizeSingleLine(data.currentTask) << "\n";
    file << "total_cycles=" << data.totalCycles << "\n";
    file << "total_focus_minutes=" << data.totalFocusMinutes << "\n";

    // Guardamos hasta los últimos 90 días para mantener el archivo liviano
    auto it = data.dailyHistory.begin();
    if (data.dailyHistory.size() > 90) {
        std::advance(it, static_cast<std::ptrdiff_t>(data.dailyHistory.size() - 90));
    }
    for (; it != data.dailyHistory.end(); ++it) {
        file << "day_" << it->first << "="
             << it->second.cycles << "," << it->second.focusMinutes << "\n";
    }

    return file.good();
}

} // namespace pomodoro
