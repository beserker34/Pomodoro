#include "ui.hpp"
#include "alarm.hpp"
#include "embedded_assets.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

namespace pomodoro {

namespace {

Color lerpColor(Color a, Color b, float t) {
    t = std::clamp(t, 0.0f, 1.0f);
    return Color{
        static_cast<unsigned char>(a.r + (b.r - a.r) * t),
        static_cast<unsigned char>(a.g + (b.g - a.g) * t),
        static_cast<unsigned char>(a.b + (b.b - a.b) * t),
        static_cast<unsigned char>(a.a + (b.a - a.a) * t),
    };
}

Color withAlpha(Color c, unsigned char alpha) {
    c.a = alpha;
    return c;
}

void appendUtf8(std::string& out, int cp) {
    if (cp < 0x80) {
        out.push_back(static_cast<char>(cp));
    } else if (cp < 0x800) {
        out.push_back(static_cast<char>(0xC0 | (cp >> 6)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    } else if (cp < 0x10000) {
        out.push_back(static_cast<char>(0xE0 | (cp >> 12)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    } else {
        out.push_back(static_cast<char>(0xF0 | (cp >> 18)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    }
}

void popLastUtf8Char(std::string& s) {
    if (s.empty()) {
        return;
    }
    while (!s.empty()) {
        const unsigned char c = static_cast<unsigned char>(s.back());
        s.pop_back();
        // Detener al eliminar el byte líder UTF-8 (no es continuation byte 10xxxxxx)
        if ((c & 0xC0) != 0x80) {
            break;
        }
    }
}

size_t utf8Length(const std::string& s) {
    size_t count = 0;
    for (unsigned char c : s) {
        if ((c & 0xC0) != 0x80) {
            ++count;
        }
    }
    return count;
}

std::string formatMinutesPretty(int totalMinutes) {
    if (totalMinutes < 60) {
        return std::to_string(totalMinutes) + "m";
    }
    const int hours = totalMinutes / 60;
    const int mins = totalMinutes % 60;
    if (mins == 0) {
        return std::to_string(hours) + "h";
    }
    return std::to_string(hours) + "h " + std::to_string(mins) + "m";
}

// Iconos vectoriales limpios para evitar dependencias de emojis entre SOs
void drawPlayIcon(Vector2 center, float size, Color color) {
    const float h = size * 0.55f;
    const float w = size * 0.50f;
    Vector2 p1{center.x - w * 0.45f, center.y - h};
    Vector2 p2{center.x - w * 0.45f, center.y + h};
    Vector2 p3{center.x + w * 0.70f, center.y};
    DrawTriangle(p1, p2, p3, color);
}

void drawPauseIcon(Vector2 center, float size, Color color) {
    const float barW = std::max(2.5f, size * 0.22f);
    const float barH = size * 0.95f;
    const float gap = size * 0.16f;
    DrawRectangleRounded({center.x - gap - barW, center.y - barH * 0.5f, barW, barH}, 0.4f, 4, color);
    DrawRectangleRounded({center.x + gap, center.y - barH * 0.5f, barW, barH}, 0.4f, 4, color);
}

void drawResetIcon(Vector2 center, float size, Color color) {
    const float r = size * 0.46f;
    DrawRing(center, r - 2.1f, r, -40.0f, 255.0f, 24, color);
    // Punta de flecha en la parte superior derecha
    const float ang = -40.0f * DEG2RAD;
    Vector2 tip{center.x + std::cos(ang) * r, center.y + std::sin(ang) * r};
    Vector2 p1{tip.x + 2.0f, tip.y - 4.5f};
    Vector2 p2{tip.x - 4.5f, tip.y - 1.0f};
    Vector2 p3{tip.x + 2.5f, tip.y + 3.0f};
    DrawTriangle(p1, p2, p3, color);
}

void drawSkipIcon(Vector2 center, float size, Color color) {
    const float h = size * 0.46f;
    const float w = size * 0.46f;
    Vector2 p1{center.x - w * 0.75f, center.y - h};
    Vector2 p2{center.x - w * 0.75f, center.y + h};
    Vector2 p3{center.x + w * 0.30f, center.y};
    DrawTriangle(p1, p2, p3, color);
    DrawRectangleRounded({center.x + w * 0.42f, center.y - h, std::max(2.2f, size * 0.16f), h * 2.0f}, 0.4f, 4, color);
}

void drawThemeIcon(Vector2 center, float size, bool isDark, Color color, Color bgColor) {
    const float r = size * 0.38f;
    if (isDark) {
        // Sol (indica cambiar a claro)
        DrawCircleV(center, r * 0.72f, color);
        for (int i = 0; i < 8; ++i) {
            const float a = static_cast<float>(i) * 45.0f * DEG2RAD;
            Vector2 s{center.x + std::cos(a) * (r * 1.05f), center.y + std::sin(a) * (r * 1.05f)};
            Vector2 e{center.x + std::cos(a) * (r * 1.48f), center.y + std::sin(a) * (r * 1.48f)};
            DrawLineEx(s, e, 1.8f, color);
        }
    } else {
        // Luna creciente (indica cambiar a oscuro)
        DrawCircleV(center, r * 1.05f, color);
        DrawCircleV({center.x + r * 0.42f, center.y - r * 0.28f}, r * 0.85f, bgColor);
    }
}

void drawFullscreenIcon(Vector2 center, float size, Color color) {
    const float h = size * 0.42f;
    const float len = size * 0.28f;
    const float t = 1.8f;
    // Esquina superior izquierda
    DrawLineEx({center.x - h, center.y - h}, {center.x - h + len, center.y - h}, t, color);
    DrawLineEx({center.x - h, center.y - h}, {center.x - h, center.y - h + len}, t, color);
    // Esquina superior derecha
    DrawLineEx({center.x + h, center.y - h}, {center.x + h - len, center.y - h}, t, color);
    DrawLineEx({center.x + h, center.y - h}, {center.x + h, center.y - h + len}, t, color);
    // Esquina inferior izquierda
    DrawLineEx({center.x - h, center.y + h}, {center.x - h + len, center.y + h}, t, color);
    DrawLineEx({center.x - h, center.y + h}, {center.x - h, center.y + h - len}, t, color);
    // Esquina inferior derecha
    DrawLineEx({center.x + h, center.y + h}, {center.x + h - len, center.y + h}, t, color);
    DrawLineEx({center.x + h, center.y + h}, {center.x + h, center.y + h - len}, t, color);
}

void drawSpeakerIcon(Vector2 center, float size, bool muted, Color color) {
    const float s = size * 0.45f;
    DrawRectangleRounded({center.x - s, center.y - s * 0.42f, s * 0.52f, s * 0.84f}, 0.25f, 3, color);
    Vector2 p1{center.x - s * 0.55f, center.y - s * 0.42f};
    Vector2 p2{center.x - s * 0.55f, center.y + s * 0.42f};
    Vector2 p3{center.x + s * 0.12f, center.y + s * 0.85f};
    Vector2 p4{center.x + s * 0.12f, center.y - s * 0.85f};
    DrawTriangle(p1, p2, p3, color);
    DrawTriangle(p1, p3, p4, color);

    if (muted) {
        DrawLineEx({center.x + s * 0.38f, center.y - s * 0.45f},
                   {center.x + s * 1.05f, center.y + s * 0.45f}, 2.0f, color);
        DrawLineEx({center.x + s * 1.05f, center.y - s * 0.45f},
                   {center.x + s * 0.38f, center.y + s * 0.45f}, 2.0f, color);
    } else {
        DrawRing({center.x + s * 0.20f, center.y}, s * 0.38f, s * 0.54f, -45.0f, 45.0f, 10, color);
        DrawRing({center.x + s * 0.20f, center.y}, s * 0.72f, s * 0.88f, -45.0f, 45.0f, 12, color);
    }
}

void drawTextCentered(Font font, const char* text, float cx, float cy, float fontSize, float spacing, Color color) {
    const Vector2 sz = MeasureTextEx(font, text, fontSize, spacing);
    DrawTextEx(font, text, {std::round(cx - sz.x * 0.5f), std::round(cy - sz.y * 0.5f)}, fontSize, spacing, color);
}

std::string ellipsizeToWidth(Font font, const std::string& text, float fontSize, float spacing, float maxWidth) {
    if (MeasureTextEx(font, text.c_str(), fontSize, spacing).x <= maxWidth) {
        return text;
    }
    std::string trimmed = text;
    while (!trimmed.empty()) {
        popLastUtf8Char(trimmed);
        std::string candidate = trimmed + "...";
        if (MeasureTextEx(font, candidate.c_str(), fontSize, spacing).x <= maxWidth) {
            return candidate;
        }
    }
    return "...";
}

} // namespace

PomodoroUI::Palette PomodoroUI::targetPalette(ThemeMode mode, Phase phase, bool paused) const {
    Palette p{};
    if (mode == ThemeMode::Dark) {
        p.bg            = {20, 22, 29, 255};
        p.surface       = {30, 34, 45, 255};
        p.surfaceHover  = {40, 45, 60, 255};
        p.border        = {51, 58, 76, 255};
        p.textPrimary   = {241, 245, 249, 255};
        p.textSecondary = {156, 168, 189, 255};
        p.textMuted     = {105, 118, 142, 255};
        p.ringTrack     = {38, 43, 57, 255};
        p.success       = {52, 211, 153, 255};
        p.danger        = {248, 113, 113, 255};
        if (paused) {
            p.accent = {245, 180, 56, 255};
        } else if (phase == Phase::Break) {
            p.accent = {45, 212, 191, 255};
        } else {
            p.accent = {249, 112, 102, 255};
        }
    } else {
        p.bg            = {246, 245, 241, 255};
        p.surface       = {255, 255, 255, 255};
        p.surfaceHover  = {240, 239, 233, 255};
        p.border        = {224, 221, 213, 255};
        p.textPrimary   = {30, 41, 59, 255};
        p.textSecondary = {100, 116, 139, 255};
        p.textMuted     = {142, 154, 172, 255};
        p.ringTrack     = {228, 225, 218, 255};
        p.success       = {16, 163, 127, 255};
        p.danger        = {220, 68, 55, 255};
        if (paused) {
            p.accent = {217, 119, 6, 255};
        } else if (phase == Phase::Break) {
            p.accent = {13, 148, 136, 255};
        } else {
            p.accent = {225, 77, 67, 255};
        }
    }
    return p;
}

void PomodoroUI::loadFonts() {
    std::vector<int> codepoints;
    codepoints.reserve(256);
    for (int cp = 32; cp <= 255; ++cp) {
        codepoints.push_back(cp);
    }
    codepoints.push_back(0x2013); // en-dash
    codepoints.push_back(0x2014); // em-dash
    codepoints.push_back(0x2022); // bullet

    auto loadOne = [&](const char* relPath, const unsigned char* memData, int memSize, int size, bool& isCustom) -> Font {
        const std::string resolved = resolveAssetPath(relPath);
        if (FileExists(resolved.c_str())) {
            Font f = LoadFontEx(resolved.c_str(), size, codepoints.data(), static_cast<int>(codepoints.size()));
            if (f.texture.id > 0) {
                SetTextureFilter(f.texture, TEXTURE_FILTER_BILINEAR);
                isCustom = true;
                return f;
            }
        }
        if (memData && memSize > 0) {
            Font f = LoadFontFromMemory(".ttf", memData, memSize, size, codepoints.data(), static_cast<int>(codepoints.size()));
            if (f.texture.id > 0) {
                SetTextureFilter(f.texture, TEXTURE_FILTER_BILINEAR);
                isCustom = true;
                return f;
            }
        }
        isCustom = false;
        return GetFontDefault();
    };

    fontRegular_ = loadOne("assets/font_regular.ttf", assets::kFontRegularTtf, assets::kFontRegularTtfSize, 40, customRegular_);
    fontBold_    = loadOne("assets/font_bold.ttf",    assets::kFontBoldTtf,    assets::kFontBoldTtfSize,    44, customBold_);
    fontMono_    = loadOne("assets/font_mono.ttf",    assets::kFontMonoTtf,    assets::kFontMonoTtfSize,    112, customMono_);
}

void PomodoroUI::init(ThemeMode initialTheme, const std::string& initialTask) {
    loadFonts();
    currentPalette_ = targetPalette(initialTheme, Phase::Focus, false);
    paletteInitialized_ = true;
    taskBuffer_ = initialTask;
}

void PomodoroUI::shutdown() {
    if (customRegular_) {
        UnloadFont(fontRegular_);
        customRegular_ = false;
    }
    if (customBold_) {
        UnloadFont(fontBold_);
        customBold_ = false;
    }
    if (customMono_) {
        UnloadFont(fontMono_);
        customMono_ = false;
    }
}

void PomodoroUI::showToast(const std::string& message, float durationSec) {
    toastText_ = message;
    toastTimer_ = durationSec;
    toastDuration_ = durationSec;
}

void PomodoroUI::triggerCompletionPulse() {
    completionPulse_ = 1.0f;
}

void PomodoroUI::handleTaskKeyboardInput(UIActions& actions, float dt) {
    int key = GetCharPressed();
    while (key > 0) {
        if (key >= 32 && utf8Length(taskBuffer_) < 64) {
            appendUtf8(taskBuffer_, key);
        }
        key = GetCharPressed();
    }

    if (IsKeyPressed(KEY_BACKSPACE)) {
        popLastUtf8Char(taskBuffer_);
        backspaceHold_ = 0.0f;
        backspaceRepeat_ = 0.0f;
    } else if (IsKeyDown(KEY_BACKSPACE)) {
        backspaceHold_ += dt;
        if (backspaceHold_ > 0.35f) {
            backspaceRepeat_ += dt;
            if (backspaceRepeat_ > 0.045f) {
                popLastUtf8Char(taskBuffer_);
                backspaceRepeat_ = 0.0f;
            }
        }
    } else {
        backspaceHold_ = 0.0f;
        backspaceRepeat_ = 0.0f;
    }

    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER) || IsKeyPressed(KEY_ESCAPE)) {
        editingTask_ = false;
        actions.taskCommitted = true;
        actions.newTask = taskBuffer_;
    }
}

UIActions PomodoroUI::updateAndDraw(const UIStateView& view, float dt) {
    UIActions actions{};
    const PomodoroTimer& timer = *view.timer;
    const AppData& data = *view.data;

    animClock_ += dt;
    if (toastTimer_ > 0.0f) {
        toastTimer_ = std::max(0.0f, toastTimer_ - dt);
    }
    if (completionPulse_ > 0.0f) {
        completionPulse_ = std::max(0.0f, completionPulse_ - dt * 0.9f);
    }

    // Interpolación suave de colores y ratio del anillo
    const Palette target = targetPalette(data.theme, timer.phase(), timer.isPaused());
    const float blend = std::min(1.0f, dt * 10.0f);
    if (!paletteInitialized_) {
        currentPalette_ = target;
        paletteInitialized_ = true;
    } else {
        currentPalette_.bg            = lerpColor(currentPalette_.bg, target.bg, blend);
        currentPalette_.surface       = lerpColor(currentPalette_.surface, target.surface, blend);
        currentPalette_.surfaceHover  = lerpColor(currentPalette_.surfaceHover, target.surfaceHover, blend);
        currentPalette_.border        = lerpColor(currentPalette_.border, target.border, blend);
        currentPalette_.textPrimary   = lerpColor(currentPalette_.textPrimary, target.textPrimary, blend);
        currentPalette_.textSecondary = lerpColor(currentPalette_.textSecondary, target.textSecondary, blend);
        currentPalette_.textMuted     = lerpColor(currentPalette_.textMuted, target.textMuted, blend);
        currentPalette_.accent        = lerpColor(currentPalette_.accent, target.accent, blend);
        currentPalette_.ringTrack     = lerpColor(currentPalette_.ringTrack, target.ringTrack, blend);
        currentPalette_.success       = lerpColor(currentPalette_.success, target.success, blend);
        currentPalette_.danger        = lerpColor(currentPalette_.danger, target.danger, blend);
    }

    const float targetRatio = timer.remainingRatio();
    displayedRatio_ += (targetRatio - displayedRatio_) * std::min(1.0f, dt * 14.0f);

    // Atajos de teclado
    const bool shiftHeld = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);
    const int stepMinutes = shiftHeld ? 1 : 5;

    if (IsKeyPressed(KEY_F11)) {
        actions.toggleFullscreen = true;
    }

    if (editingTask_) {
        handleTaskKeyboardInput(actions, dt);
    } else {
        if (IsKeyPressed(KEY_SPACE)) actions.togglePause = true;
        if (IsKeyPressed(KEY_R))     actions.resetBlock = true;
        if (IsKeyPressed(KEY_S))     actions.skipPhase = true;
        if (IsKeyPressed(KEY_M))     actions.toggleLofi = true;
        if (IsKeyPressed(KEY_T))     actions.toggleTheme = true;
        if (IsKeyPressed(KEY_A))     actions.toggleAlarmMute = true;
        if (IsKeyPressed(KEY_P))     actions.testAlarm = true;
        if (IsKeyPressed(KEY_E)) {
            editingTask_ = true;
            taskBuffer_ = data.currentTask;
        }
        if (IsKeyPressed(KEY_ONE))   actions.selectPreset = 0;
        if (IsKeyPressed(KEY_TWO))   actions.selectPreset = 1;
        if (IsKeyPressed(KEY_THREE)) actions.selectPreset = 2;

        if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_EQUAL) || IsKeyPressed(KEY_KP_ADD)) {
            actions.adjustMinutes = stepMinutes;
        }
        if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_MINUS) || IsKeyPressed(KEY_KP_SUBTRACT)) {
            actions.adjustMinutes = -stepMinutes;
        }
    }

    // Medidas responsivas de la ventana
    const float w = static_cast<float>(GetScreenWidth());
    const float h = static_cast<float>(GetScreenHeight());
    const Vector2 mouse = GetMousePosition();
    const bool click = IsMouseButtonPressed(MOUSE_LEFT_BUTTON);
    bool hoverInteractive = false;
    bool hoverText = false;

    const float padX = std::clamp(w * 0.045f, 16.0f, 36.0f);
    const float contentW = std::min(w - padX * 2.0f, 640.0f);
    const float contentX = (w - contentW) * 0.5f;
    const float compact = (w < 490.0f || h < 590.0f) ? 1.0f : 0.0f;

    // Alturas de bandas principales
    const float topY = std::clamp(h * 0.032f, 14.0f, 26.0f);
    const float headerH = compact ? 36.0f : 40.0f;
    const float taskY = topY + headerH + (compact ? 10.0f : 14.0f);
    const float taskH = compact ? 36.0f : 40.0f;

    const float footerH = compact ? 106.0f : 118.0f;
    const float footerY = h - footerH - (compact ? 12.0f : 18.0f);

    const float controlsH = compact ? 44.0f : 50.0f;
    const float controlsY = footerY - controlsH - (compact ? 14.0f : 20.0f);

    // Zona central disponible para el anillo
    const float ringTop = taskY + taskH + 10.0f;
    const float ringBottom = controlsY - 12.0f;
    const float availRingH = std::max(150.0f, ringBottom - ringTop);
    const float availRingW = contentW;
    const float outerR = std::clamp(std::min(availRingH * 0.47f, availRingW * 0.36f), 82.0f, 185.0f);
    const float ringThick = std::clamp(outerR * 0.088f, 8.0f, 16.0f);
    const float innerR = outerR - ringThick;
    const Vector2 ringCenter{w * 0.5f, (ringTop + ringBottom) * 0.5f};

    BeginDrawing();
    ClearBackground(currentPalette_.bg);

    // -------------------------------------------------------------------------
    // 1. HEADER: Presets + Botón Tema + Pantalla completa
    // -------------------------------------------------------------------------
    const float iconBtnW = headerH;
    const float iconGap = 8.0f;
    const float rightGroupW = iconBtnW * 2.0f + iconGap;
    const float presetGroupW = std::min(contentW - rightGroupW - 12.0f, 300.0f);
    const Rectangle presetBg{contentX, topY, presetGroupW, headerH};
    DrawRectangleRounded(presetBg, 0.38f, 8, currentPalette_.surface);
    DrawRectangleRoundedLinesEx(presetBg, 0.38f, 8, 1.0f, currentPalette_.border);

    const float segPad = 4.0f;
    const float segW = (presetGroupW - segPad * 2.0f) / static_cast<float>(kPresets.size());
    for (int i = 0; i < static_cast<int>(kPresets.size()); ++i) {
        const Rectangle seg{
            presetBg.x + segPad + segW * static_cast<float>(i),
            presetBg.y + segPad,
            segW,
            headerH - segPad * 2.0f
        };
        const bool selected = (timer.presetIndex() == i);
        const bool hovered = CheckCollisionPointRec(mouse, seg);
        if (hovered) {
            hoverInteractive = true;
            if (click && !selected) {
                actions.selectPreset = i;
            }
        }

        if (selected) {
            DrawRectangleRounded(seg, 0.38f, 8, currentPalette_.accent);
        } else if (hovered) {
            DrawRectangleRounded(seg, 0.38f, 8, currentPalette_.surfaceHover);
        }

        const Color txtColor = selected ? WHITE : currentPalette_.textSecondary;
        const float fSize = compact ? 14.0f : 15.0f;
        drawTextCentered(fontBold_, kPresets[i].id,
                         seg.x + seg.width * 0.5f, seg.y + seg.height * 0.5f,
                         fSize, 0.5f, txtColor);
    }

    // Botón de tema (Oscuro / Claro)
    const Rectangle themeBtn{contentX + contentW - rightGroupW, topY, iconBtnW, headerH};
    const bool themeHover = CheckCollisionPointRec(mouse, themeBtn);
    if (themeHover) {
        hoverInteractive = true;
        if (click) actions.toggleTheme = true;
    }
    const Color themeBg = themeHover ? currentPalette_.surfaceHover : currentPalette_.surface;
    DrawRectangleRounded(themeBtn, 0.38f, 8, themeBg);
    DrawRectangleRoundedLinesEx(themeBtn, 0.38f, 8, 1.0f, currentPalette_.border);
    drawThemeIcon({themeBtn.x + themeBtn.width * 0.5f, themeBtn.y + themeBtn.height * 0.5f},
                  headerH * 0.50f, data.theme == ThemeMode::Dark,
                  currentPalette_.textPrimary, themeBg);

    // Botón de pantalla completa
    const Rectangle fsBtn{themeBtn.x + iconBtnW + iconGap, topY, iconBtnW, headerH};
    const bool fsHover = CheckCollisionPointRec(mouse, fsBtn);
    if (fsHover) {
        hoverInteractive = true;
        if (click) actions.toggleFullscreen = true;
    }
    DrawRectangleRounded(fsBtn, 0.38f, 8, fsHover ? currentPalette_.surfaceHover : currentPalette_.surface);
    DrawRectangleRoundedLinesEx(fsBtn, 0.38f, 8, 1.0f, currentPalette_.border);
    drawFullscreenIcon({fsBtn.x + fsBtn.width * 0.5f, fsBtn.y + fsBtn.height * 0.5f},
                       headerH * 0.48f, currentPalette_.textSecondary);

    // -------------------------------------------------------------------------
    // 2. CAMPO DE TAREA ACTUAL
    // -------------------------------------------------------------------------
    const Rectangle taskBox{contentX, taskY, contentW, taskH};
    const bool taskHover = CheckCollisionPointRec(mouse, taskBox);
    if (taskHover) {
        hoverText = true;
    }
    if (click) {
        if (taskHover && !editingTask_) {
            editingTask_ = true;
            taskBuffer_ = data.currentTask;
        } else if (!taskHover && editingTask_) {
            editingTask_ = false;
            actions.taskCommitted = true;
            actions.newTask = taskBuffer_;
        }
    }

    DrawRectangleRounded(taskBox, 0.32f, 8, currentPalette_.surface);
    DrawRectangleRoundedLinesEx(taskBox, 0.32f, 8,
                                editingTask_ ? 1.8f : 1.0f,
                                editingTask_ ? currentPalette_.accent : currentPalette_.border);

    const float taskFontSize = compact ? 15.0f : 16.0f;
    const std::string& shownTask = editingTask_ ? taskBuffer_ : data.currentTask;
    const float taskInnerPad = 14.0f;
    const float maxTaskTextW = taskBox.width - taskInnerPad * 2.0f - 10.0f;

    if (shownTask.empty() && !editingTask_) {
        const char* placeholder = "¿En qué te enfocas ahora? (clic o tecla E)";
        const std::string fitted = ellipsizeToWidth(fontRegular_, placeholder, taskFontSize, 0.4f, maxTaskTextW);
        drawTextCentered(fontRegular_, fitted.c_str(),
                         taskBox.x + taskBox.width * 0.5f, taskBox.y + taskBox.height * 0.5f,
                         taskFontSize, 0.4f, currentPalette_.textMuted);
    } else {
        const std::string fitted = editingTask_
            ? shownTask
            : ellipsizeToWidth(fontRegular_, shownTask, taskFontSize, 0.4f, maxTaskTextW);
        const Vector2 tSize = MeasureTextEx(fontRegular_, fitted.c_str(), taskFontSize, 0.4f);
        float textX = taskBox.x + (taskBox.width - tSize.x) * 0.5f;
        if (tSize.x > maxTaskTextW) {
            textX = taskBox.x + taskBox.width - taskInnerPad - tSize.x;
        }
        const float textY = taskBox.y + (taskBox.height - tSize.y) * 0.5f;

        BeginScissorMode(static_cast<int>(taskBox.x + 8), static_cast<int>(taskBox.y),
                         static_cast<int>(taskBox.width - 16), static_cast<int>(taskBox.height));
        DrawTextEx(fontRegular_, fitted.c_str(), {std::round(textX), std::round(textY)},
                   taskFontSize, 0.4f, currentPalette_.textPrimary);

        if (editingTask_ && (static_cast<int>(animClock_ * 2.2f) % 2 == 0)) {
            const float caretX = textX + tSize.x + 2.0f;
            DrawLineEx({caretX, taskBox.y + 8.0f}, {caretX, taskBox.y + taskBox.height - 8.0f},
                       2.0f, currentPalette_.accent);
        }
        EndScissorMode();
    }

    // -------------------------------------------------------------------------
    // 3. ANILLO DE PROGRESO CIRCULAR Y RELOJ CENTRAL
    // -------------------------------------------------------------------------
    // Halo sutil exterior (pulsa al completar un bloque)
    const float glowExtra = completionPulse_ * 14.0f;
    const unsigned char glowAlpha = static_cast<unsigned char>(
        std::clamp(18.0f + completionPulse_ * 70.0f, 0.0f, 120.0f));
    DrawRing(ringCenter, outerR - 1.0f, outerR + 6.0f + glowExtra, 0.0f, 360.0f, 96,
             withAlpha(currentPalette_.accent, glowAlpha));

    // Pista base del anillo
    DrawRing(ringCenter, innerR, outerR, 0.0f, 360.0f, 96, currentPalette_.ringTrack);

    // Arco de tiempo restante (empieza en las 12:00 = -90 grados)
    const float clampedRatio = std::clamp(displayedRatio_, 0.0f, 1.0f);
    if (clampedRatio > 0.001f) {
        const float startDeg = -90.0f;
        const float endDeg = startDeg + 360.0f * clampedRatio;
        const float pausePulse = timer.isPaused() ? (0.72f + 0.28f * std::sin(animClock_ * 4.0f)) : 1.0f;
        Color arcColor = currentPalette_.accent;
        arcColor.a = static_cast<unsigned char>(255.0f * pausePulse);

        DrawRing(ringCenter, innerR, outerR, startDeg, endDeg, 96, arcColor);

        // Extremos redondeados para acabado moderno
        const float midR = (innerR + outerR) * 0.5f;
        const float capR = (outerR - innerR) * 0.5f;
        const Vector2 startCap{
            ringCenter.x + std::cos(startDeg * DEG2RAD) * midR,
            ringCenter.y + std::sin(startDeg * DEG2RAD) * midR
        };
        const Vector2 endCap{
            ringCenter.x + std::cos(endDeg * DEG2RAD) * midR,
            ringCenter.y + std::sin(endDeg * DEG2RAD) * midR
        };
        DrawCircleV(startCap, capR, arcColor);
        DrawCircleV(endCap, capR, arcColor);
    }

    // Badge de fase dentro del anillo
    const char* badgeText = timer.isPaused()
        ? "PAUSADO"
        : (timer.phase() == Phase::Break ? "DESCANSO" : "ENFOQUE");
    const float badgeFontSize = std::clamp(outerR * 0.125f, 12.0f, 18.0f);
    const Vector2 badgeTextSz = MeasureTextEx(fontBold_, badgeText, badgeFontSize, 1.6f);
    const Rectangle badgeRec{
        ringCenter.x - (badgeTextSz.x + 22.0f) * 0.5f,
        ringCenter.y - outerR * 0.52f - (badgeTextSz.y + 8.0f) * 0.5f,
        badgeTextSz.x + 22.0f,
        badgeTextSz.y + 8.0f
    };
    DrawRectangleRounded(badgeRec, 0.85f, 8, withAlpha(currentPalette_.accent, 34));
    drawTextCentered(fontBold_, badgeText,
                     badgeRec.x + badgeRec.width * 0.5f, badgeRec.y + badgeRec.height * 0.5f,
                     badgeFontSize, 1.6f, currentPalette_.accent);

    // Reloj grande monoespaciado
    const char* timeStr = TextFormat("%02d:%02d", timer.displayMinutes(), timer.displaySeconds());
    const float clockFontSize = std::clamp(outerR * 0.54f, 44.0f, 96.0f);
    drawTextCentered(fontMono_, timeStr, ringCenter.x, ringCenter.y - outerR * 0.03f,
                     clockFontSize, 1.0f, currentPalette_.textPrimary);

    // Subtítulo del preset actual
    const Preset& preset = timer.currentPreset();
    const char* subText = TextFormat("%s  ·  %dm / %dm", preset.subtitle, preset.focusMinutes, preset.breakMinutes);
    const float subFontSize = std::clamp(outerR * 0.11f, 11.0f, 16.0f);
    drawTextCentered(fontRegular_, subText, ringCenter.x, ringCenter.y + outerR * 0.28f,
                     subFontSize, 0.4f, currentPalette_.textSecondary);

    // Botones compactos de ajuste de tiempo (-5m / +5m, o -1m / +1m con Shift)
    const float adjBtnW = std::clamp(outerR * 0.34f, 42.0f, 56.0f);
    const float adjBtnH = std::clamp(outerR * 0.17f, 22.0f, 28.0f);
    const float adjGap = 10.0f;
    const float adjY = ringCenter.y + outerR * 0.46f;
    const Rectangle minusBtn{ringCenter.x - adjBtnW - adjGap * 0.5f, adjY, adjBtnW, adjBtnH};
    const Rectangle plusBtn{ringCenter.x + adjGap * 0.5f, adjY, adjBtnW, adjBtnH};

    const bool minusHover = CheckCollisionPointRec(mouse, minusBtn);
    const bool plusHover = CheckCollisionPointRec(mouse, plusBtn);
    if (minusHover) {
        hoverInteractive = true;
        if (click) actions.adjustMinutes = -stepMinutes;
    }
    if (plusHover) {
        hoverInteractive = true;
        if (click) actions.adjustMinutes = stepMinutes;
    }

    DrawRectangleRounded(minusBtn, 0.55f, 8, minusHover ? currentPalette_.surfaceHover : currentPalette_.surface);
    DrawRectangleRoundedLinesEx(minusBtn, 0.55f, 8, 1.0f, currentPalette_.border);
    drawTextCentered(fontBold_, TextFormat("-%dm", stepMinutes),
                     minusBtn.x + minusBtn.width * 0.5f, minusBtn.y + minusBtn.height * 0.5f,
                     std::clamp(adjBtnH * 0.56f, 11.0f, 14.0f), 0.3f, currentPalette_.textSecondary);

    DrawRectangleRounded(plusBtn, 0.55f, 8, plusHover ? currentPalette_.surfaceHover : currentPalette_.surface);
    DrawRectangleRoundedLinesEx(plusBtn, 0.55f, 8, 1.0f, currentPalette_.border);
    drawTextCentered(fontBold_, TextFormat("+%dm", stepMinutes),
                     plusBtn.x + plusBtn.width * 0.5f, plusBtn.y + plusBtn.height * 0.5f,
                     std::clamp(adjBtnH * 0.56f, 11.0f, 14.0f), 0.3f, currentPalette_.textSecondary);

    // -------------------------------------------------------------------------
    // 4. CONTROLES PRINCIPALES: Reiniciar | Pausar/Reanudar | Saltar
    // -------------------------------------------------------------------------
    const float btnGap = 12.0f;
    const float sideBtnW = std::clamp(contentW * 0.25f, 92.0f, 136.0f);
    const float mainBtnW = std::clamp(contentW * 0.38f, 145.0f, 200.0f);
    const float totalCtrlW = sideBtnW * 2.0f + mainBtnW + btnGap * 2.0f;
    const float ctrlStartX = (w - totalCtrlW) * 0.5f;

    const Rectangle resetBtn{ctrlStartX, controlsY, sideBtnW, controlsH};
    const Rectangle playBtn{resetBtn.x + sideBtnW + btnGap, controlsY, mainBtnW, controlsH};
    const Rectangle skipBtn{playBtn.x + mainBtnW + btnGap, controlsY, sideBtnW, controlsH};

    const bool resetHover = CheckCollisionPointRec(mouse, resetBtn);
    const bool playHover = CheckCollisionPointRec(mouse, playBtn);
    const bool skipHover = CheckCollisionPointRec(mouse, skipBtn);

    if (resetHover) {
        hoverInteractive = true;
        if (click) actions.resetBlock = true;
    }
    if (playHover) {
        hoverInteractive = true;
        if (click) actions.togglePause = true;
    }
    if (skipHover) {
        hoverInteractive = true;
        if (click) actions.skipPhase = true;
    }

    const float ctrlFont = compact ? 14.0f : 16.0f;

    // Reiniciar
    DrawRectangleRounded(resetBtn, 0.45f, 10, resetHover ? currentPalette_.surfaceHover : currentPalette_.surface);
    DrawRectangleRoundedLinesEx(resetBtn, 0.45f, 10, 1.0f, currentPalette_.border);
    drawResetIcon({resetBtn.x + 22.0f, resetBtn.y + resetBtn.height * 0.5f}, 15.0f, currentPalette_.textSecondary);
    drawTextCentered(fontBold_, "Reiniciar", resetBtn.x + resetBtn.width * 0.5f + 9.0f,
                     resetBtn.y + resetBtn.height * 0.5f, ctrlFont, 0.3f, currentPalette_.textPrimary);

    // Pausar / Reanudar (botón primario con color de acento)
    Color primaryFill = currentPalette_.accent;
    if (playHover) {
        primaryFill = lerpColor(primaryFill, WHITE, 0.12f);
    }
    DrawRectangleRounded(playBtn, 0.45f, 10, primaryFill);
    const char* playLabel = timer.isPaused() ? "Reanudar" : "Pausar";
    const float playCenterY = playBtn.y + playBtn.height * 0.5f;
    if (timer.isPaused()) {
        drawPlayIcon({playBtn.x + 28.0f, playCenterY}, 15.0f, WHITE);
    } else {
        drawPauseIcon({playBtn.x + 28.0f, playCenterY}, 14.0f, WHITE);
    }
    drawTextCentered(fontBold_, playLabel, playBtn.x + playBtn.width * 0.5f + 9.0f,
                     playCenterY, ctrlFont + 1.0f, 0.4f, WHITE);

    // Saltar
    DrawRectangleRounded(skipBtn, 0.45f, 10, skipHover ? currentPalette_.surfaceHover : currentPalette_.surface);
    DrawRectangleRoundedLinesEx(skipBtn, 0.45f, 10, 1.0f, currentPalette_.border);
    drawSkipIcon({skipBtn.x + 24.0f, skipBtn.y + skipBtn.height * 0.5f}, 15.0f, currentPalette_.textSecondary);
    drawTextCentered(fontBold_, "Saltar", skipBtn.x + skipBtn.width * 0.5f + 9.0f,
                     skipBtn.y + skipBtn.height * 0.5f, ctrlFont, 0.3f, currentPalette_.textPrimary);

    // -------------------------------------------------------------------------
    // 5. TARJETA INFERIOR: Audio (Lofi + Alarma) y Estadísticas
    // -------------------------------------------------------------------------
    const Rectangle footerCard{contentX, footerY, contentW, footerH};
    DrawRectangleRounded(footerCard, 0.22f, 10, currentPalette_.surface);
    DrawRectangleRoundedLinesEx(footerCard, 0.22f, 10, 1.0f, currentPalette_.border);

    const float cardPad = 12.0f;
    const float row1Y = footerCard.y + 10.0f;
    const float row1H = compact ? 32.0f : 36.0f;

    // Botón Lofi
    const float lofiW = compact ? 104.0f : 124.0f;
    const Rectangle lofiBtn{footerCard.x + cardPad, row1Y, lofiW, row1H};
    const bool lofiHover = CheckCollisionPointRec(mouse, lofiBtn);
    if (lofiHover) {
        hoverInteractive = true;
        if (click) actions.toggleLofi = true;
    }

    const Color lofiFill = view.lofiActive
        ? withAlpha(currentPalette_.success, 34)
        : (lofiHover ? currentPalette_.surfaceHover : currentPalette_.bg);
    const Color lofiBorder = view.lofiActive ? currentPalette_.success : currentPalette_.border;
    DrawRectangleRounded(lofiBtn, 0.45f, 8, lofiFill);
    DrawRectangleRoundedLinesEx(lofiBtn, 0.45f, 8, 1.0f, lofiBorder);

    const float dotPulse = view.lofiActive ? (0.65f + 0.35f * std::sin(animClock_ * 5.0f)) : 1.0f;
    Color dotColor = view.lofiActive ? currentPalette_.success : currentPalette_.textMuted;
    dotColor.a = static_cast<unsigned char>(255.0f * dotPulse);
    DrawCircleV({lofiBtn.x + 15.0f, lofiBtn.y + lofiBtn.height * 0.5f}, 4.2f, dotColor);
    drawTextCentered(fontBold_, view.lofiActive ? "Lofi ON" : "Lofi OFF",
                     lofiBtn.x + lofiBtn.width * 0.5f + 6.0f, lofiBtn.y + lofiBtn.height * 0.5f,
                     compact ? 13.0f : 14.0f, 0.3f,
                     view.lofiActive ? currentPalette_.success : currentPalette_.textSecondary);

    // Controles de alarma a la derecha: [Mute] [Slider Vol] [Probar]
    const float testBtnW = compact ? 64.0f : 76.0f;
    const Rectangle testBtn{footerCard.x + footerCard.width - cardPad - testBtnW, row1Y, testBtnW, row1H};
    const bool testHover = CheckCollisionPointRec(mouse, testBtn);
    if (testHover) {
        hoverInteractive = true;
        if (click) actions.testAlarm = true;
    }

    const Color testFill = view.alarmPlaying
        ? withAlpha(currentPalette_.accent, 40)
        : (testHover ? currentPalette_.surfaceHover : currentPalette_.bg);
    DrawRectangleRounded(testBtn, 0.45f, 8, testFill);
    DrawRectangleRoundedLinesEx(testBtn, 0.45f, 8, 1.0f,
                                view.alarmPlaying ? currentPalette_.accent : currentPalette_.border);
    drawTextCentered(fontBold_, view.alarmPlaying ? "Parar" : "Probar",
                     testBtn.x + testBtn.width * 0.5f, testBtn.y + testBtn.height * 0.5f,
                     compact ? 12.5f : 13.5f, 0.3f,
                     view.alarmPlaying ? currentPalette_.accent : currentPalette_.textSecondary);

    const float muteBtnW = row1H;
    const float sliderLeft = lofiBtn.x + lofiBtn.width + 12.0f + muteBtnW + 10.0f;
    const float sliderRight = testBtn.x - 12.0f;
    const Rectangle muteBtn{lofiBtn.x + lofiBtn.width + 12.0f, row1Y, muteBtnW, row1H};

    const bool muteHover = CheckCollisionPointRec(mouse, muteBtn);
    if (muteHover) {
        hoverInteractive = true;
        if (click) actions.toggleAlarmMute = true;
    }
    DrawRectangleRounded(muteBtn, 0.45f, 8, muteHover ? currentPalette_.surfaceHover : currentPalette_.bg);
    DrawRectangleRoundedLinesEx(muteBtn, 0.45f, 8, 1.0f, currentPalette_.border);
    drawSpeakerIcon({muteBtn.x + muteBtn.width * 0.5f, muteBtn.y + muteBtn.height * 0.5f},
                    row1H * 0.52f, data.alarmMuted,
                    data.alarmMuted ? currentPalette_.danger : currentPalette_.textSecondary);

    // Slider interactivo de volumen de alarma
    if (sliderRight - sliderLeft > 36.0f) {
        const float trackH = 6.0f;
        const float trackY = row1Y + (row1H - trackH) * 0.5f;
        const Rectangle sliderTrack{sliderLeft, trackY, sliderRight - sliderLeft, trackH};
        const Rectangle sliderHit{sliderLeft - 6.0f, row1Y, (sliderRight - sliderLeft) + 12.0f, row1H};

        const bool sliderHover = CheckCollisionPointRec(mouse, sliderHit);
        if (sliderHover) {
            hoverInteractive = true;
            if (click) {
                draggingVolume_ = true;
            }
        }
        if (draggingVolume_) {
            hoverInteractive = true;
            if (IsMouseButtonDown(MOUSE_LEFT_BUTTON)) {
                const float ratio = std::clamp((mouse.x - sliderTrack.x) / sliderTrack.width, 0.0f, 1.0f);
                actions.alarmVolumeChanged = true;
                actions.newAlarmVolume = ratio;
            } else {
                draggingVolume_ = false;
                actions.alarmVolumeCommitted = true;
            }
        }

        const float shownVol = data.alarmMuted ? 0.0f : data.alarmVolume;
        DrawRectangleRounded(sliderTrack, 0.9f, 6, currentPalette_.ringTrack);
        if (shownVol > 0.01f) {
            DrawRectangleRounded({sliderTrack.x, sliderTrack.y, sliderTrack.width * shownVol, trackH},
                                 0.9f, 6, currentPalette_.accent);
        }
        const float knobX = sliderTrack.x + sliderTrack.width * shownVol;
        DrawCircleV({knobX, trackY + trackH * 0.5f}, draggingVolume_ ? 7.5f : 6.2f,
                    data.alarmMuted ? currentPalette_.textMuted : currentPalette_.textPrimary);
    }

    // Separador sutil dentro de la tarjeta
    const float divY = row1Y + row1H + 9.0f;
    DrawLineEx({footerCard.x + cardPad, divY},
               {footerCard.x + footerCard.width - cardPad, divY},
               1.0f, withAlpha(currentPalette_.border, 160));

    // Fila 2: Estadísticas de hoy e histórico
    const std::string todayMinsStr = formatMinutesPretty(view.todayStats.focusMinutes);
    const char* statsText = (contentW < 420.0f)
        ? TextFormat("Hoy: %d ciclos · %s   |   Total: %d",
                     view.todayStats.cycles, todayMinsStr.c_str(), data.totalCycles)
        : TextFormat("Hoy: %d ciclos · %s enfocados   |   Total: %d ciclos",
                     view.todayStats.cycles, todayMinsStr.c_str(), data.totalCycles);

    const float statsY = divY + (compact ? 17.0f : 20.0f);
    drawTextCentered(fontBold_, statsText,
                     footerCard.x + footerCard.width * 0.5f, statsY,
                     compact ? 13.0f : 14.5f, 0.3f, currentPalette_.textPrimary);

    // Fila 3: Leyenda adaptable de atajos (nunca se corta)
    const char* hints = (contentW < 440.0f)
        ? "Espacio: Pausa · R: Reset · S: Skip · M: Lofi · T: Tema"
        : "Espacio: Pausa · R: Reset · S: Skip · M: Lofi · T: Tema · +/-: Min · 1-3: Presets";
    const std::string fittedHints = ellipsizeToWidth(fontRegular_, hints, compact ? 11.5f : 12.5f, 0.25f,
                                                     footerCard.width - cardPad * 2.0f);
    drawTextCentered(fontRegular_, fittedHints.c_str(),
                     footerCard.x + footerCard.width * 0.5f, footerCard.y + footerCard.height - (compact ? 12.0f : 14.0f),
                     compact ? 11.5f : 12.5f, 0.25f, currentPalette_.textMuted);

    // -------------------------------------------------------------------------
    // 6. TOAST FLOTANTE DE RETROALIMENTACIÓN
    // -------------------------------------------------------------------------
    if (toastTimer_ > 0.0f && !toastText_.empty()) {
        float alpha = 1.0f;
        if (toastTimer_ < 0.45f) {
            alpha = toastTimer_ / 0.45f;
        } else if (toastDuration_ - toastTimer_ < 0.18f) {
            alpha = (toastDuration_ - toastTimer_) / 0.18f;
        }
        alpha = std::clamp(alpha, 0.0f, 1.0f);

        const float toastFont = 14.0f;
        const Vector2 tSz = MeasureTextEx(fontBold_, toastText_.c_str(), toastFont, 0.3f);
        const float toastW = std::min(contentW, tSz.x + 30.0f);
        const float toastH = 34.0f;
        const Rectangle toastRec{(w - toastW) * 0.5f, controlsY - toastH - 10.0f, toastW, toastH};

        Color bgT = (data.theme == ThemeMode::Dark) ? Color{15, 17, 23, 255} : Color{30, 41, 59, 255};
        bgT.a = static_cast<unsigned char>(235.0f * alpha);
        DrawRectangleRounded(toastRec, 0.5f, 8, bgT);
        DrawRectangleRoundedLinesEx(toastRec, 0.5f, 8, 1.0f,
                                    withAlpha(currentPalette_.accent, static_cast<unsigned char>(180.0f * alpha)));

        Color txtT = WHITE;
        txtT.a = static_cast<unsigned char>(255.0f * alpha);
        drawTextCentered(fontBold_, toastText_.c_str(),
                         toastRec.x + toastRec.width * 0.5f, toastRec.y + toastRec.height * 0.5f,
                         toastFont, 0.3f, txtT);
    }

    // Cursor contextual
    if (hoverText) {
        SetMouseCursor(MOUSE_CURSOR_IBEAM);
    } else if (hoverInteractive) {
        SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);
    } else {
        SetMouseCursor(MOUSE_CURSOR_DEFAULT);
    }

    EndDrawing();
    return actions;
}

} // namespace pomodoro
