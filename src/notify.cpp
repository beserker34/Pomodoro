#include "notify.hpp"

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <fcntl.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

namespace pomodoro {

#ifdef _WIN32
namespace {
std::string escapePowerShellSingleQuoted(const std::string& s) {
    std::string out;
    out.reserve(s.size() + 8);
    for (char c : s) {
        if (c == '\'') {
            out += "''";
        } else if (c == '\r' || c == '\n') {
            out.push_back(' ');
        } else {
            out.push_back(c);
        }
    }
    return out;
}
} // namespace
#endif

void sendDesktopNotification(const std::string& title, const std::string& body) {
#ifdef _WIN32
    MessageBeep(MB_ICONASTERISK);

    const std::string safeTitle = escapePowerShellSingleQuoted(title);
    const std::string safeBody = escapePowerShellSingleQuoted(body);
    std::string cmd =
        "powershell.exe -NoProfile -NonInteractive -WindowStyle Hidden -Command \""
        "Add-Type -AssemblyName System.Windows.Forms; "
        "Add-Type -AssemblyName System.Drawing; "
        "$n = New-Object System.Windows.Forms.NotifyIcon; "
        "$n.Icon = [System.Drawing.SystemIcons]::Information; "
        "$n.Visible = $true; "
        "$n.ShowBalloonTip(4000, '" + safeTitle + "', '" + safeBody + "', [System.Windows.Forms.ToolTipIcon]::Info); "
        "Start-Sleep -Milliseconds 4200; "
        "$n.Dispose()\"";

    STARTUPINFOA si{};
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_HIDE;

    PROCESS_INFORMATION pi{};
    if (CreateProcessA(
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
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
    }
#else
    // Double-fork para lanzar notify-send sin bloquear ni dejar procesos zombie.
    const pid_t first = fork();
    if (first < 0) {
        return;
    }
    if (first == 0) {
        const pid_t second = fork();
        if (second == 0) {
            const int devNull = open("/dev/null", O_RDWR);
            if (devNull >= 0) {
                dup2(devNull, STDIN_FILENO);
                dup2(devNull, STDOUT_FILENO);
                dup2(devNull, STDERR_FILENO);
                if (devNull > STDERR_FILENO) {
                    close(devNull);
                }
            }
            execlp("notify-send", "notify-send",
                   "-a", "Mi Pomodoro",
                   "-u", "normal",
                   title.c_str(),
                   body.c_str(),
                   static_cast<char*>(nullptr));
            _exit(0);
        }
        _exit(0);
    }
    int status = 0;
    waitpid(first, &status, 0);
#endif
}

} // namespace pomodoro
