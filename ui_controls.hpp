#pragma once
#include "raylib.h"
#include "ui_theme.hpp"
#include "app_state.hpp"

namespace UI
{
    // ── Primitives ────────────────────────────────────────────────────────────
    void  Label    (const char* t, float x, float y, Color c = DIM);
    void  Header   (const char* t, float x, float y, float w);
    int   IntField (float x, float y, float w, int val, int lo, int hi, const char* label, Vector2 mouse);
    float FloatField(float x, float y, float w, float val, float step, float lo, float hi, const char* label, Vector2 mouse);
    void  TextField(float x, float y, float w, char* buf, int size, bool active, const char* label);

    struct Button
    {
        Rectangle   rect;
        const char* label   = "";
        bool        hovered = false;
        bool        pressed = false;
        void Update(Vector2 mouse);
        void Draw  (Color accent = ACCENT) const;
    };

    // ── Helpers ───────────────────────────────────────────────────────────────
    void HandleTextInput(char* buf, int bufSize, bool& active, int maxLen = 253);
    void DrawTextureFit (Texture2D tex, Rectangle dst);
    void DrawSoundWave  (float x, float y, float w, float h, const std::string& path, bool hasSound);
    void DrawCheckerboard(float x, float y, float w, float h);

    // ── Sheet management ──────────────────────────────────────────────────────
    void AddSheet (AppState& a, const char* path);
    void LoadSheet(AppState& a);

    // ── Panels ────────────────────────────────────────────────────────────────
    void DrawTopBar         (AppState& a, Vector2 mouse, float scrW);
    void DrawStatusBar      (AppState& a, float scrW, float y);
    void UpdateSafety       (AppState& a, float dt);
    void DrawSheetPanel     (AppState& a, float x, float y, float w, float h, Vector2 mouse);
    void DrawCanvas         (AppState& a, float x, float y, float w, float h);
    void DrawPropertiesPanel(AppState& a, float x, float y, float w, float h, Vector2 mouse);
    void DrawTimeline       (AppState& a, float x, float y, float w, float h, Vector2 mouse, float dt);
    void DrawPlayerTab      (AppState& a, Rectangle view, Vector2 mouse);
    void DrawSaveModal      (AppState& a, Vector2 mouse);
    void DrawConfirmModal   (AppState& a, Vector2 mouse);
    void DrawDragOverlay    (AppState& a, Vector2 mouse);
    void ResetDirtyState    (AppState& a, const char* savedPath = nullptr);
}
