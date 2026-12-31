#include "alarm.hpp"
#include "lofi.hpp"
#include "notify.hpp"
#include "raylib.h"
#include "storage.hpp"
#include "timer.hpp"
#include "types.hpp"
#include "ui.hpp"

#include <cstdio>
#include <string>

int main() {
    using namespace pomodoro;

    AppData appData{};
    loadAppData(appData);

    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT | FLAG_VSYNC_HINT);
    InitWindow(560, 690, "Mi Pomodoro");
    SetWindowMinSize(420, 540);
    SetTargetFPS(60);

    PomodoroTimer timer;
    timer.init(appData.presetIndex);

    AlarmAudio alarm;
    alarm.init(appData.alarmVolume, appData.alarmMuted);

    LofiPlayer lofi;

    PomodoroUI ui;
    ui.init(appData.theme, appData.currentTask);

    std::string lastWindowTitle;
    bool prevLofiActive = false;

    while (!WindowShouldClose()) {
        const float dt = GetFrameTime();

        // Actualizar temporizador de alta precisión (std::chrono)
        const TimerEvent ev = timer.update();
        if (ev.phaseCompleted) {
            alarm.playPhaseAlert();
            ui.triggerCompletionPulse();

            if (ev.completedPhase == Phase::Focus) {
                const std::string today = getTodayDateKey();
                DayStats& ds = appData.statsForDay(today);
                ds.cycles += 1;
                ds.focusMinutes += ev.completedMinutes;
                appData.totalCycles += 1;
                appData.totalFocusMinutes += ev.completedMinutes;
                saveAppData(appData);

                ui.showToast("¡Bloque completado! +1 ciclo · Hora de descansar", 3.5f);
                sendDesktopNotification(
                    "¡Bloque de enfoque completado!",
                    "Completaste " + std::to_string(ev.completedMinutes) +
                    " min. Tómate un descanso de " +
                    std::to_string(timer.currentPreset().breakMinutes) + " min.");
            } else {
                ui.showToast("Descanso terminado · ¡De vuelta al enfoque!", 3.5f);
                sendDesktopNotification(
                    "Descanso terminado",
                    "Listo para un nuevo bloque de enfoque de " +
                    std::to_string(timer.currentPreset().focusMinutes) + " min.");
            }
        }

        // Verificar si el proceso de lofi terminó inesperadamente
        const bool lofiActive = lofi.isActive();
        if (prevLofiActive && !lofiActive) {
            ui.showToast(lofi.lastStatus(), 3.0f);
        }
        prevLofiActive = lofiActive;

        // Actualizar título dinámico de la ventana solo cuando cambie
        char titleBuf[128];
        const char* phaseName = (timer.phase() == Phase::Break) ? "DESCANSO" : "ENFOQUE";
        if (timer.isPaused()) {
            std::snprintf(titleBuf, sizeof(titleBuf), "[PAUSA %02d:%02d] %s - Mi Pomodoro",
                          timer.displayMinutes(), timer.displaySeconds(), phaseName);
        } else {
            std::snprintf(titleBuf, sizeof(titleBuf), "[%02d:%02d] %s - Mi Pomodoro",
                          timer.displayMinutes(), timer.displaySeconds(), phaseName);
        }
        if (lastWindowTitle != titleBuf) {
            lastWindowTitle = titleBuf;
            SetWindowTitle(titleBuf);
        }

        // Renderizar UI y recolectar acciones
        const std::string todayKey = getTodayDateKey();
        UIStateView view{};
        view.timer = &timer;
        view.data = &appData;
        view.todayStats = appData.getStatsForDay(todayKey);
        view.lofiActive = lofiActive;
        view.alarmPlaying = alarm.isPlaying();
        view.alarmLoaded = alarm.isLoaded();

        const UIActions actions = ui.updateAndDraw(view, dt);

        if (actions.toggleFullscreen) {
            ToggleBorderlessWindowed();
        }

        if (actions.togglePause) {
            alarm.stop();
            timer.togglePause();
        }

        if (actions.resetBlock) {
            alarm.stop();
            timer.resetBlock();
            ui.showToast("Bloque reiniciado");
        }

        if (actions.skipPhase) {
            alarm.stop();
            const bool wasFocus = (timer.phase() == Phase::Focus);
            timer.skipPhase();
            ui.showToast(wasFocus
                ? "Bloque saltado (sin contar ciclo)"
                : "Descanso saltado · Volviendo a enfoque");
        }

        if (actions.selectPreset >= 0 && actions.selectPreset != timer.presetIndex()) {
            alarm.stop();
            timer.selectPreset(actions.selectPreset);
            appData.presetIndex = actions.selectPreset;
            saveAppData(appData);
            ui.showToast(std::string("Modo ") + timer.currentPreset().label +
                         " (" + timer.currentPreset().subtitle + ")");
        }

        if (actions.adjustMinutes != 0) {
            const int applied = timer.adjustMinutes(actions.adjustMinutes);
            if (applied != 0) {
                const char* sign = applied > 0 ? "+" : "";
                ui.showToast(std::string("Tiempo ajustado: ") + sign + std::to_string(applied) + " min", 1.8f);
            }
        }

        if (actions.toggleTheme) {
            appData.theme = (appData.theme == ThemeMode::Dark) ? ThemeMode::Light : ThemeMode::Dark;
            saveAppData(appData);
            ui.showToast(appData.theme == ThemeMode::Dark ? "Tema oscuro" : "Tema claro", 1.6f);
        }

        if (actions.toggleLofi) {
            const bool nowOn = lofi.toggle();
            prevLofiActive = nowOn;
            ui.showToast(lofi.lastStatus());
        }

        if (actions.toggleAlarmMute) {
            appData.alarmMuted = !appData.alarmMuted;
            alarm.setMuted(appData.alarmMuted);
            saveAppData(appData);
            ui.showToast(appData.alarmMuted ? "Alarma silenciada" : "Alarma activada");
        }

        if (actions.alarmVolumeChanged) {
            appData.alarmVolume = actions.newAlarmVolume;
            if (appData.alarmMuted && appData.alarmVolume > 0.01f) {
                appData.alarmMuted = false;
                alarm.setMuted(false);
            }
            alarm.setVolume(appData.alarmVolume);
        }

        if (actions.alarmVolumeCommitted) {
            saveAppData(appData);
        }

        if (actions.testAlarm) {
            if (!alarm.isLoaded()) {
                ui.showToast("No se encontró assets/alarma.mp3", 2.8f);
            } else if (appData.alarmMuted) {
                ui.showToast("Alarma silenciada (pulsa A para activar)", 2.2f);
            } else {
                const bool playing = alarm.toggleTest();
                ui.showToast(playing ? "Probando alarma..." : "Alarma detenida", 1.6f);
            }
        }

        if (actions.taskCommitted) {
            if (appData.currentTask != actions.newTask) {
                appData.currentTask = actions.newTask;
                saveAppData(appData);
                ui.showToast(appData.currentTask.empty() ? "Tarea limpiada" : "Tarea guardada", 1.6f);
            }
        }
    }

    saveAppData(appData);
    lofi.stop();
    ui.shutdown();
    alarm.shutdown();
    CloseWindow();
    return 0;
}
