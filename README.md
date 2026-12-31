# Mi Pomodoro

Temporizador Pomodoro minimalista y multiplataforma (Linux y Windows) escrito en C++17 con Raylib.

## Descarga rápida (1 clic)

- **Windows (ejecutable portable, 1 solo archivo):**  
  [Descargar `pomodoro.exe`](https://github.com/beserker34/pomodoro/releases/latest/download/pomodoro.exe)  
  *No requiere instalación, DLLs ni descomprimir carpetas: descarga y haz doble clic.*
- **Linux (binario portable):**  
  [Descargar `pomodoro-linux`](https://github.com/beserker34/pomodoro/releases/latest/download/pomodoro-linux)

## Características

- **Ejecutable 100% portable**: las fuentes y el sonido de alarma van embebidos dentro del binario.
- **Interfaz moderna y responsive**: anillo de progreso circular animado, botones clickeables, tipografía nítida (Ubuntu + Ubuntu Mono) y adaptación automática a cualquier tamaño de ventana o pantalla completa.
- **Modo oscuro y claro**: cambia al instante con la tecla `T` o el botón en la barra superior.
- **Presets integrados**: `90/20` (Ultradiano), `50/10` (Profundo) y `25/5` (Clásico), además de ajuste rápido de minutos (`+/-`).
- **Temporizador preciso**: basado en `std::chrono::steady_clock` (no se desfasa al minimizar) con tiempo restante en el título de la ventana.
- **Tarea actual y estadísticas persistentes**: escribe en qué estás trabajando y guarda automáticamente tus ciclos y minutos enfocados por día (`~/.config/mi-pomodoro/data.cfg` en Linux, `%APPDATA%/mi-pomodoro/data.cfg` en Windows).
- **Audio y notificaciones**:
  - Control de volumen, silencio y botón de prueba para la alarma.
  - Radio Lofi integrada con gestión limpia de proceso (en Linux controla solo su propio proceso `mpv`/`ffplay`, sin afectar otras instancias; en Windows reproduce en segundo plano y se detiene al instante).
  - Notificaciones de escritorio al finalizar cada bloque.
  - Saltar bloque (`S`) cambia de fase sin sumar ciclos falsos.

## Atajos de teclado

| Tecla | Acción |
| --- | --- |
| `Espacio` | Pausar / Reanudar |
| `R` | Reiniciar bloque actual |
| `S` | Saltar fase (sin contar ciclo) |
| `1` / `2` / `3` | Cambiar preset (`90/20`, `50/10`, `25/5`) |
| `↑` / `↓` o `+` / `-` | Ajustar `+5` / `-5` min (mantén `Shift` para `±1` min) |
| `E` | Editar tarea actual (`Enter` o `Esc` para guardar) |
| `M` | Activar / Silenciar Radio Lofi |
| `A` | Silenciar / Activar alarma |
| `P` | Probar / Detener sonido de alarma |
| `T` | Alternar tema Oscuro / Claro |
| `F11` | Pantalla completa sin bordes |

## Compilación

```bash
# Compilar y ejecutar en Linux
make run

# Compilar solo Linux portable (build/pomodoro)
make linux

# Compilar ejecutable portable de Windows desde WSL/Linux (build/pomodoro.exe)
make windows

# Generar ejecutables listos para distribuir (dist/pomodoro.exe y dist/pomodoro-linux)
make dist

# Limpiar compilación
make clean
```

## Estructura del proyecto

```text
pomodoro/
├── .github/workflows/release.yml   # Compila y publica Releases automáticos al subir un tag v*
├── assets/                         # Alarma MP3 y fuentes TTF (embebidas al compilar)
├── tools/embed_assets.py           # Genera los recursos embebidos en el binario
├── src/
│   ├── main.cpp                    # Punto de entrada y bucle principal
│   ├── types.hpp                   # Tipos compartidos, presets y datos persistentes
│   ├── timer.*                     # Temporizador de alta precisión (std::chrono)
│   ├── storage.*                   # Guardado de configuración y estadísticas diarias
│   ├── alarm.*                     # Audio de alarma (volumen, mute, prueba + fallback embebido)
│   ├── lofi.*                      # Reproductor de radio Lofi aislado por proceso
│   ├── notify.*                    # Notificaciones de escritorio (Linux / Windows)
│   └── ui.*                        # Interfaz gráfica moderna (temas, anillo, controles)
├── Makefile
└── .gitignore
```
