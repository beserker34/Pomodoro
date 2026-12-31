#include "lofi.hpp"

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <csignal>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

namespace pomodoro {

namespace {
constexpr const char* kLofiStreamUrl = "https://streams.ilovemusic.de/iloveradio17.mp3";
} // namespace

LofiPlayer::LofiPlayer() = default;

LofiPlayer::~LofiPlayer() {
    stop();
}

bool LofiPlayer::start() {
    if (isActive()) {
        return true;
    }

#ifdef _WIN32
    std::string cmd =
        "powershell.exe -NoProfile -NonInteractive -WindowStyle Hidden -STA -Command \""
        "Add-Type -AssemblyName System.Windows.Forms; "
        "$w = New-Object -ComObject WMPlayer.OCX; "
        "$w.settings.volume = 70; "
        "$w.URL = '" + std::string(kLofiStreamUrl) + "'; "
        "$w.controls.play(); "
        "while ($true) { [System.Windows.Forms.Application]::DoEvents(); Start-Sleep -Milliseconds 100 }\"";

    STARTUPINFOA si{};
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_HIDE;

    PROCESS_INFORMATION pi{};
    if (!CreateProcessA(
            nullptr,
            cmd.data(),
            nullptr,
            nullptr,
            FALSE,
            CREATE_NO_WINDOW,
            nullptr,
            nullptr,
            &si,
            &pi)) {
        lastStatus_ = "No se pudo iniciar la radio Lofi";
        active_ = false;
        return false;
    }

    // Job Object garantiza que el audio se detenga incluso si la app se cierra bruscamente.
    HANDLE job = CreateJobObjectA(nullptr, nullptr);
    if (job != nullptr) {
        JOBOBJECT_EXTENDED_LIMIT_INFORMATION jeli{};
        jeli.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
        if (SetInformationJobObject(job, JobObjectExtendedLimitInformation, &jeli, sizeof(jeli)) &&
            AssignProcessToJobObject(job, pi.hProcess)) {
            jobHandle_ = job;
        } else {
            CloseHandle(job);
        }
    }

    CloseHandle(pi.hThread);
    processHandle_ = pi.hProcess;
    active_ = true;
    lastStatus_ = "Radio Lofi activada";
    return true;
#else
    const pid_t child = fork();
    if (child < 0) {
        lastStatus_ = "Error al iniciar reproductor Lofi";
        active_ = false;
        return false;
    }

    if (child == 0) {
        // Nuevo grupo de procesos para poder detener solo esta instancia.
        setsid();

        const int devNull = open("/dev/null", O_RDWR);
        if (devNull >= 0) {
            dup2(devNull, STDIN_FILENO);
            dup2(devNull, STDOUT_FILENO);
            dup2(devNull, STDERR_FILENO);
            if (devNull > STDERR_FILENO) {
                close(devNull);
            }
        }

        execlp("mpv", "mpv",
               "--ao=pulse,pipewire,alsa",
               "--no-video",
               "--really-quiet",
               "--cache=no",
               kLofiStreamUrl,
               static_cast<char*>(nullptr));

        // Fallback a ffplay si mpv no está disponible.
        execlp("ffplay", "ffplay",
               "-nodisp",
               "-autoexit",
               "-loglevel", "quiet",
               kLofiStreamUrl,
               static_cast<char*>(nullptr));

        _exit(127);
    }

    pid_ = static_cast<int>(child);
    active_ = true;
    lastStatus_ = "Radio Lofi activada";
    return true;
#endif
}

void LofiPlayer::stop() {
#ifdef _WIN32
    if (processHandle_ != nullptr) {
        HANDLE h = static_cast<HANDLE>(processHandle_);
        TerminateProcess(h, 0);
        WaitForSingleObject(h, 250);
        CloseHandle(h);
        processHandle_ = nullptr;
    }
    if (jobHandle_ != nullptr) {
        CloseHandle(static_cast<HANDLE>(jobHandle_));
        jobHandle_ = nullptr;
    }
#else
    if (pid_ > 0) {
        const pid_t target = static_cast<pid_t>(pid_);
        // Termina únicamente el grupo de procesos creado por este Pomodoro.
        kill(-target, SIGTERM);

        int status = 0;
        bool exited = false;
        for (int i = 0; i < 10; ++i) {
            const pid_t res = waitpid(target, &status, WNOHANG);
            if (res == target || res < 0) {
                exited = true;
                break;
            }
            usleep(15000);
        }

        if (!exited) {
            kill(-target, SIGKILL);
            waitpid(target, &status, 0);
        }
        pid_ = -1;
    }
#endif
    active_ = false;
    lastStatus_ = "Radio Lofi silenciada";
}

bool LofiPlayer::toggle() {
    if (isActive()) {
        stop();
        return false;
    }
    return start();
}

bool LofiPlayer::isActive() {
    if (!active_) {
        return false;
    }

#ifdef _WIN32
    if (processHandle_ == nullptr) {
        active_ = false;
        return false;
    }
    HANDLE h = static_cast<HANDLE>(processHandle_);
    const DWORD waitResult = WaitForSingleObject(h, 0);
    if (waitResult != WAIT_TIMEOUT) {
        CloseHandle(h);
        processHandle_ = nullptr;
        if (jobHandle_ != nullptr) {
            CloseHandle(static_cast<HANDLE>(jobHandle_));
            jobHandle_ = nullptr;
        }
        active_ = false;
        lastStatus_ = "La radio Lofi se detuvo";
    }
#else
    if (pid_ <= 0) {
        active_ = false;
        return false;
    }
    int status = 0;
    const pid_t res = waitpid(static_cast<pid_t>(pid_), &status, WNOHANG);
    if (res > 0 || res < 0) {
        pid_ = -1;
        active_ = false;
        lastStatus_ = "Instala mpv o ffplay para usar Radio Lofi";
    }
#endif

    return active_;
}

} // namespace pomodoro
