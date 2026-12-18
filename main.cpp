#include "raylib.h"

int main()
{
    InitWindow(400, 300, "Mi pomodoro");
    SetTargetFPS(60);
    float tiempoRestante = 90 * 60;
    bool enpausa = true;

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
        int minutos = (int)tiempoRestante / 60;
        int segundos = (int)tiempoRestante % 60;
        BeginDrawing();
        ClearBackground(RAYWHITE);
        DrawText(TextFormat("%02d:%02d", minutos, segundos), 120, 120, 60, DARKGRAY);
        EndDrawing();
    }

    CloseWindow();
    return 0;
}