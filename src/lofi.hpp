#pragma once

#include <string>

namespace pomodoro {

class LofiPlayer {
public:
    LofiPlayer();
    ~LofiPlayer();

    LofiPlayer(const LofiPlayer&) = delete;
    LofiPlayer& operator=(const LofiPlayer&) = delete;

    bool start();
    void stop();
    bool toggle();
    bool isActive();
    const std::string& lastStatus() const { return lastStatus_; }

private:
#ifdef _WIN32
    void* processHandle_ = nullptr;
    void* jobHandle_ = nullptr;
#else
    int pid_ = -1;
#endif
    bool active_ = false;
    std::string lastStatus_;
};

} // namespace pomodoro
