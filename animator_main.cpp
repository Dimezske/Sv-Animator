// animator_main.cpp — SproutVale Sprite Animator
//
// Entry point only. Panels → ui_controls.cpp. State → app_state.hpp.
// Theme → ui_theme.hpp. File format → svam.hpp.

#include "raylib.h"
#include "svam.hpp"
#include "app_state.hpp"
#include "ui_controls.hpp"
#include "ui_theme.hpp"

#include <algorithm>

// Layout constants (pixels)
static constexpr float TOP_H      = 44.0f;
static constexpr float STATUS_H   = 28.0f;
static constexpr float TIMELINE_H = 60.0f;
static constexpr int   PANEL_L_W  = 320;
static constexpr int   PANEL_R_W  = 320;

int main()
{
    InitWindow(1500, 900, "SproutVale  //  Sprite Animator");
    SetWindowState(FLAG_WINDOW_RESIZABLE);
    SetTargetFPS(60);
    SetExitKey(0);

    AppState a;

    // Default document
    a.doc.frameW        = 128;   a.doc.frameH        = 128;
    a.doc.cols          = 6;     a.doc.rows           = 1;
    a.doc.offsetRight_x = -22.0f; a.doc.offsetRight_y = -24.0f;
    a.doc.offsetLeft_x  = -13.0f; a.doc.offsetLeft_y  = -24.0f;
    a.doc.offsetUp_x    = -57.0f; a.doc.offsetUp_y    = -38.0f;
    a.doc.offsetDown_x  = -33.0f; a.doc.offsetDown_y  = -11.0f;

    // Default clips
    const char* defaultClips[] = {
        "idle_right", "idle_left", "idle_up", "idle_down", "reload_right", "reload_left"
    };
    for (int i = 0; i < 6; i++)
    {
        SvamClip c; c.name = defaultClips[i];
        SvamFrame f; f.sheetCol = i; f.sheetRow = 0; f.duration = 0.1f;
        c.frames.push_back(f);
        a.doc.clips.push_back(c);
    }

    UI::LoadSheet(a);
    UI::ResetDirtyState(a, a.saveModalBuf);

    while (!a.quitRequested)
    {
        if (WindowShouldClose())
        {
            if (a.dirty) a.exitConfirmOpen = true;
            else break;
        }

        float   dt    = GetFrameTime();
        float   scrW  = (float)GetScreenWidth();
        float   scrH  = (float)GetScreenHeight();
        Vector2 mouse = GetMousePosition();

        a.statusTimer -= dt;

        // Canvas zoom (scroll wheel over canvas only)
        {
            float wheel    = GetMouseWheelMove();
            Rectangle canR = { (float)PANEL_L_W, TOP_H,
                                scrW - PANEL_L_W - PANEL_R_W,
                                scrH - TOP_H - STATUS_H - TIMELINE_H };
            if (wheel != 0.0f && CheckCollisionPointRec(mouse, canR))
                a.canvasZoom = std::clamp(a.canvasZoom + wheel * 0.25f, 0.25f, 12.0f);
        }

        // Release drag on mouse-up anywhere
        if (!IsMouseButtonDown(MOUSE_LEFT_BUTTON))
        {
            a.draggingFrame       = false;
            a.draggingPlayerFrame = false;
        }

        float contentH = scrH - TOP_H - STATUS_H - TIMELINE_H;
        float canvasX  = (float)PANEL_L_W;
        float canvasW  = scrW - PANEL_L_W - PANEL_R_W;

        BeginDrawing();
        ClearBackground(BG);

        UI::DrawTopBar(a, mouse, scrW);

        if (a.tabs.active == Tabs::SPRITESHEET)
        {
            UI::DrawSheetPanel     (a, 0,                    TOP_H, (float)PANEL_L_W, contentH, mouse);
            UI::DrawCanvas         (a, canvasX,              TOP_H, canvasW,          contentH);
            UI::DrawPropertiesPanel(a, scrW - PANEL_R_W,     TOP_H, (float)PANEL_R_W, contentH, mouse);
            UI::DrawTimeline       (a, 0, TOP_H + contentH,  scrW,  TIMELINE_H,       mouse, dt);
        }
        else
        {
            Rectangle mainView = { canvasX, TOP_H, canvasW, contentH };
            UI::DrawPlayerTab(a, mainView, mouse);
            DrawRectangle(0,                     (int)TOP_H, PANEL_L_W, (int)contentH, PANEL);
            DrawRectangle((int)(scrW - PANEL_R_W), (int)TOP_H, PANEL_R_W, (int)contentH, PANEL);
        }

        UI::UpdateSafety(a, dt);
        UI::DrawStatusBar   (a, scrW, TOP_H + contentH + TIMELINE_H);
        UI::DrawDragOverlay (a, mouse);
        UI::DrawSaveModal   (a, mouse);
        UI::DrawConfirmModal(a, mouse);

        EndDrawing();
    }

    for (auto& s : a.sheets)
        if (s.loaded) UnloadTexture(s.tex);
    for (auto& s : a.playerSheets)
        if (s.loaded) UnloadTexture(s.tex);
    CloseWindow();
    return 0;
}
