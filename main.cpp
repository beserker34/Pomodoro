#include "raylib.h"

int main()
{
    InitWindow(400, 300, "Mi pomodoro");
    InitAudioDevice();
    SetTargetFPS(60);
    float tiempoRestante = 5;
    bool enpausa = false;
    bool endescanso = false;
    Sound alarma = LoadSound("assets/alarma.mp3");

    while (!WindowShouldClose())
    {
        if (IsKeyPressed(KEY_SPACE))
        {
            enpausa = !enpausa;
        }

        if (tiempoRestante > 0 && !enpausa)
        {
            tiempoRestante -= GetFrameTime();
        }
        if (tiempoRestante <= 0)
        {
            PlaySound(alarma);

            endescanso = !endescanso;

            if (endescanso)
            {
                tiempoRestante = 20 * 60;
            }
            else
            {
                tiempoRestante = 90 * 60;
            }
        }

        int minutos = (int)tiempoRestante / 60;
        int segundos = (int)tiempoRestante % 60;
        BeginDrawing();
        ClearBackground(RAYWHITE);
        DrawText(TextFormat("%02d:%02d", minutos, segundos), 120, 120, 60, DARKGRAY);
        EndDrawing();
    }

    UnloadSound(alarma);
    CloseAudioDevice();
    CloseWindow();
    return 0;
}