# Pomodoro Timer (C++ & Raylib)

Aplicación de temporizador Pomodoro minimalista y multiplataforma escrita en **C++** con **Raylib**. Pensada para sesiones de enfoque profundo (**90 min de trabajo / 20 min de descanso**) con contador de ciclos, alarma sonora y radio Lofi en vivo.

## Características
- **Ciclos 90/20:** Alterna automáticamente entre bloques de `ENFOQUE` y `DESCANSO` con alarma al finalizar cada fase.
- **Contador de ciclos:** Registra cuántos bloques de trabajo has completado en la sesión.
- **Interfaz adaptable:** El reloj y los indicadores se centran dinámicamente al redimensionar la ventana o usar pantalla completa.
- **Indicadores claros:** Aviso visual de `PAUSADO` en rojo y estado de la radio Lofi (`ON` / `OFF`).
- **Radio Lofi en vivo:** Activa o silencia música ambiental con una sola tecla.

## Controles
| Tecla | Acción |
| :--- | :--- |
| `ESPACIO` | Pausar / Reanudar el temporizador |
| `S` | Saltar a la siguiente fase (*Skip*) |
| `M` | Activar / Desactivar la radio Lofi |
| `F11` | Alternar pantalla completa sin bordes |

## Descarga (Sin compilar)
Ve a la sección de [**Releases**](../../releases/latest) y descarga la versión para tu sistema:

### Windows
1. Descarga y descomprime `pomodoro-windows.zip`.
2. Haz doble clic en `pomodoro.exe` *(mantén la carpeta `assets/` junto al ejecutable para que suene la alarma)*.
3. Al presionar `M`, la radio Lofi se abrirá en tu navegador o reproductor predeterminado.

### Linux
1. Descarga y descomprime el paquete:
   ```bash
   tar -xzvf pomodoro-linux.tar.gz
