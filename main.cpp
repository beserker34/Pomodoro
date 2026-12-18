#include "raylib.h"
#include <cstdlib>

int main()
{   
    SetConfigFlags(FLAG_WINDOW_RESIZABLE);
    InitWindow(400, 300, "Mi pomodoro");
    InitAudioDevice();
    SetTargetFPS(60);

    float tiempoRestante = 90 * 60;
    bool enpausa = false;
    bool endescanso = false;
    Sound alarma = LoadSound("assets/alarma.mp3");
    bool lofiactiva = false;
    int ciclosCompletados = 0;

    while (!WindowShouldClose())
    {   
        if (IsKeyPressed(KEY_F11))
        {
            ToggleBorderlessWindowed();
        }

        if (IsKeyPressed(KEY_M))
        {
            lofiactiva = !lofiactiva;

            if (lofiactiva)
            {
                #ifdef _WIN32
                    OpenURL("https://streams.ilovemusic.de/iloveradio17.mp3");
                #else
                    system("mpv --ao=pulse --no-video --really-quiet --cache=no https://streams.ilovemusic.de/iloveradio17.mp3 >/dev/null 2>&1 &");
                #endif
            }
            else
            {
                #ifndef _WIN32
                    system("pkill mpv");
                #endif
            }
        }

        if (IsKeyPressed(KEY_SPACE))
        {
            enpausa = !enpausa;
        }

        if (tiempoRestante > 0 && !enpausa)
        {
            tiempoRestante -= GetFrameTime();
        }

        // Skip con la tecla S (o si el tiempo llega a 0)
        if (tiempoRestante <= 0 || IsKeyPressed(KEY_S))
        {
            if (tiempoRestante <= 0)
            {
                PlaySound(alarma);
            }

            if (!endescanso)
            {
                // Terminaste un bloque de trabajo (90 min) -> cuenta un ciclo
                ciclosCompletados++;
                endescanso = true;
                tiempoRestante = 20 * 60;
            }
            else
            {
                // Terminaste el descanso (20 min) -> vuelve a trabajo
                endescanso = false;
                tiempoRestante = 90 * 60;
            }
        }

        int minutos = (int)tiempoRestante / 60;
        int segundos = (int)tiempoRestante % 60;

        BeginDrawing();
        ClearBackground(RAYWHITE);

        // Contador de ciclos y fase actual
        const char* textoCiclos = TextFormat("Ciclos: %d  |  %s", ciclosCompletados, endescanso ? "DESCANSO" : "ENFOQUE");
        int ciclosX = (GetScreenWidth() - MeasureText(textoCiclos, 20)) / 2;
        DrawText(textoCiclos, ciclosX, 20, 20, endescanso ? DARKGREEN : DARKGRAY);

        // Reloj centrado dinámicamente
        const char* textoTiempo = TextFormat("%02d:%02d", minutos, segundos);
        int tamanoFuente = 60;
        int posX = (GetScreenWidth() - MeasureText(textoTiempo, tamanoFuente)) / 2;
        int posY = (GetScreenHeight() - tamanoFuente) / 2;
        DrawText(textoTiempo, posX, posY, tamanoFuente, DARKGRAY);

        // Aviso de pausa
        if (enpausa)
        {
            const char* textoPausa = "PAUSADO";
            int pausaX = (GetScreenWidth() - MeasureText(textoPausa, 24)) / 2;
            DrawText(textoPausa, pausaX, posY - 40, 24, RED);
        }

        // Aviso de la radio lofi
        const char* textoRadio = lofiactiva ? "Radio Lofi: ON  (M para mutear)" : "Radio Lofi: OFF (M para escuchar)";
        Color colorRadio = lofiactiva ? DARKGREEN : GRAY;
        int radioX = (GetScreenWidth() - MeasureText(textoRadio, 20)) / 2;
        DrawText(textoRadio, radioX, GetScreenHeight() - 60, 20, colorRadio);

        // Controles
        const char* textoControles = "ESPACIO: Pausar  |  S: Skip  |  M: Lofi  |  F11: Pantalla completa";
        int controlesX = (GetScreenWidth() - MeasureText(textoControles, 16)) / 2;
        DrawText(textoControles, controlesX, GetScreenHeight() - 30, 16, LIGHTGRAY);

        EndDrawing();
    }

    UnloadSound(alarma);
    CloseAudioDevice();
    #ifndef _WIN32
        system("pkill mpv");
    #endif
    CloseWindow();
    return 0;
}