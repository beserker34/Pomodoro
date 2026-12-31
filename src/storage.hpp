#pragma once

#include "types.hpp"
#include <string>

namespace pomodoro {

std::string getTodayDateKey();
std::string getDataFilePath();
bool loadAppData(AppData& data);
bool saveAppData(const AppData& data);

} // namespace pomodoro
