// ui_controls.cpp — SproutVale Sprite Animator UI
#include "ui_controls.hpp"
#include "app_state.hpp"
#include "svam.hpp"
#include "player_io.hpp"

#include <cstdio>
#include <cstring>
#include <cmath>
#include <string>
#include <algorithm>
#include <vector>

namespace UI
{

// =============================================================================
// PRIMITIVES
// =============================================================================

void Label(const char* t, float x, float y, Color c)
{
    DrawText(t, (int)x, (int)y, 11, c);
}

void Header(const char* t, float x, float y, float w)
{
    DrawRectangle((int)x, (int)y, (int)w, 22, PANEL2);
    DrawRectangleLinesEx({ x, y, w, 22 }, 1, BORDER);
    DrawText(t, (int)(x + 8), (int)(y + 5), 11, ACCENT);
}

// Shared hold-repeat state for +/- fields
static int s_holdCount = 0;

static bool FireHold(bool hovered)
{
    if (IsMouseButtonDown(MOUSE_LEFT_BUTTON) && hovered)
        s_holdCount++;
    else if (!IsMouseButtonDown(MOUSE_LEFT_BUTTON))
        s_holdCount = 0;
    return IsMouseButtonPressed(MOUSE_LEFT_BUTTON) || s_holdCount > 20;
}

static void DrawStepper(float x, float y, float w)
{
    const float bw = 22.0f;
    DrawRectangle((int)x,        (int)y, (int)w,  22, PANEL2);
    DrawRectangleLinesEx({ x, y, w, 22 }, 1, BORDER);
    DrawText("-", (int)(x + 7),       (int)(y + 4), 13, TEXT);
    DrawText("+", (int)(x + w - 16),  (int)(y + 4), 13, ACCENT);
    (void)bw;
}

int IntField(float x, float y, float w, int val, int lo, int hi,
             const char* label, Vector2 mouse)
{
    const float bw = 22.0f;
    Rectangle minus = { x, y, bw, 22 };
    Rectangle plus  = { x + w - bw, y, bw, 22 };

    DrawStepper(x, y, w);
    bool hM = CheckCollisionPointRec(mouse, minus);
    bool hP = CheckCollisionPointRec(mouse, plus);
    DrawRectangleRec(minus, hM ? ColorAlpha(ACCENT, 0.2f) : PANEL2);
    DrawRectangleRec(plus,  hP ? ColorAlpha(ACCENT, 0.2f) : PANEL2);

    char buf[16];
    snprintf(buf, sizeof(buf), "%d", val);
    int tw = MeasureText(buf, 11);
    DrawText(buf, (int)(x + bw + (w - bw * 2) * 0.5f - tw * 0.5f), (int)(y + 5), 11, TEXT);
    if (label) Label(label, x, y - 14);

    if (hM && FireHold(hM)) val = std::max(lo, val - 1);
    if (hP && FireHold(hP)) val = std::min(hi, val + 1);
    return val;
}

float FloatField(float x, float y, float w, float val, float step,
                 float lo, float hi, const char* label, Vector2 mouse)
{
    const float bw = 22.0f;
    Rectangle minus = { x, y, bw, 22 };
    Rectangle plus  = { x + w - bw, y, bw, 22 };

    DrawStepper(x, y, w);
    bool hM = CheckCollisionPointRec(mouse, minus);
    bool hP = CheckCollisionPointRec(mouse, plus);
    DrawRectangleRec(minus, hM ? ColorAlpha(ACCENT, 0.2f) : PANEL2);
    DrawRectangleRec(plus,  hP ? ColorAlpha(ACCENT, 0.2f) : PANEL2);

    char buf[24];
    snprintf(buf, sizeof(buf), "%.1f", val);
    int tw = MeasureText(buf, 11);
    DrawText(buf, (int)(x + bw + (w - bw * 2) * 0.5f - tw * 0.5f), (int)(y + 5), 11, TEXT);
    if (label) Label(label, x, y - 14);

    if (hM && FireHold(hM)) val = std::clamp(val - step, lo, hi);
    if (hP && FireHold(hP)) val = std::clamp(val + step, lo, hi);
    return val;
}

void TextField(float x, float y, float w, char* buf, int, bool active, const char* label)
{
    Rectangle r = { x, y, w, 22 };
    DrawRectangleRec(r, PANEL2);
    DrawRectangleLinesEx(r, 1, active ? ACCENT : BORDER);
    DrawText(buf, (int)(x + 6), (int)(y + 5), 11, TEXT);
    if (label) Label(label, x, y - 14);
    if (active && (int)(GetTime() * 2) % 2 == 0)
    {
        int tw = MeasureText(buf, 11);
        DrawRectangle((int)(x + 6 + tw), (int)(y + 4), 1, 14, TEXT);
    }
}

void Button::Update(Vector2 mouse)
{
    hovered = CheckCollisionPointRec(mouse, rect);
    pressed = hovered && IsMouseButtonPressed(MOUSE_LEFT_BUTTON);
}

void Button::Draw(Color accent) const
{
    DrawRectangleRec(rect, hovered ? ColorAlpha(accent, 0.25f) : PANEL2);
    DrawRectangleLinesEx(rect, 1, hovered ? accent : BORDER);
    int tw = MeasureText(label, 12);
    DrawText(label,
             (int)(rect.x + rect.width  * 0.5f - tw * 0.5f),
             (int)(rect.y + rect.height * 0.5f - 6),
             12, hovered ? accent : TEXT);
}

// =============================================================================
// HELPERS
// =============================================================================

void HandleTextInput(char* buf, int bufSize, bool& active, int maxLen)
{
    if (!active) return;
    int key = GetCharPressed();
    while (key > 0)
    {
        int len = (int)strlen(buf);
        if (key >= 32 && key <= 125 && len < maxLen && len < bufSize - 1)
        {
            buf[len]     = (char)key;
            buf[len + 1] = '\0';
        }
        key = GetCharPressed();
    }
    static float bsHold = 0.0f;
    if (IsKeyDown(KEY_BACKSPACE))
    {
        bsHold += GetFrameTime();
        bool fire = IsKeyPressed(KEY_BACKSPACE) || (bsHold > 0.45f && fmodf(bsHold, 0.05f) < GetFrameTime());
        if (fire) { int len = (int)strlen(buf); if (len > 0) buf[len - 1] = '\0'; }
    }
    else bsHold = 0.0f;
    if (IsKeyPressed(KEY_ENTER)) active = false;
}

void DrawTextureFit(Texture2D tex, Rectangle dst)
{
    float s = std::min(dst.width / (float)tex.width, dst.height / (float)tex.height);
    float w = tex.width * s, h = tex.height * s;
    Rectangle nd = { dst.x + (dst.width - w) * 0.5f, dst.y + (dst.height - h) * 0.5f, w, h };
    DrawTexturePro(tex, { 0, 0, (float)tex.width, (float)tex.height }, nd, { 0, 0 }, 0.0f, WHITE);
}

void DrawCheckerboard(float x, float y, float w, float h)
{
    const int gs = 8;
    BeginScissorMode((int)x, (int)y, (int)w, (int)h);
    for (int gy = 0; gy * gs < (int)h + gs; gy++)
        for (int gx = 0; gx * gs < (int)w + gs; gx++)
        {
            Color c = (gx + gy) % 2 == 0 ? Color{ 20, 22, 28, 255 } : Color{ 28, 30, 38, 255 };
            DrawRectangle((int)(x + gx * gs), (int)(y + gy * gs), gs, gs, c);
        }
    EndScissorMode();
}

void DrawSoundWave(float x, float y, float w, float h, const std::string& path, bool hasSound)
{
    DrawRectangle((int)x, (int)y, (int)w, (int)h, PANEL2);
    DrawRectangleLinesEx({ x, y, w, h }, 1, BORDER);
    if (!hasSound) { Label("no sound", x + w * 0.5f - 25, y + h * 0.5f - 5, DIM); return; }
    int seed = 0; for (char c : path) seed += c;
    float midY = y + h * 0.5f, barW = 3.0f, gap = 2.0f;
    int bars = (int)(w / (barW + gap));
    for (int i = 0; i < bars; i++)
    {
        float t = (float)i / bars;
        float amp = 0.3f + 0.7f * std::abs(std::sin(t * 18.0f + seed * 0.3f));
        float barH = amp * (h * 0.8f), bx = x + i * (barW + gap);
        DrawRectangle((int)bx, (int)(midY - barH * 0.5f), (int)barW, (int)barH, ColorAlpha(SOUND, 0.7f));
    }
    std::string name = path;
    if (name.size() > 20) name = "..." + name.substr(name.size() - 17);
    DrawText(name.c_str(), (int)(x + 4), (int)(y + h - 15), 10, DIM);
}

// =============================================================================
// SHEET MANAGEMENT
// =============================================================================

void AddSheet(AppState& a, const char* path)
{
    if (!path || path[0] == '\0') { a.SetStatus("FAILED: empty path"); return; }
    SheetEntry e{};
    snprintf(e.path, sizeof(e.path), "%s", path);
    e.tex    = LoadTexture(path);
    e.loaded = (e.tex.id > 0);
    if (!e.loaded) { a.SetStatus(std::string("FAILED: ") + path); return; }
    a.sheets.push_back(e);
    a.activeSheet = (int)a.sheets.size() - 1;
    a.SyncActiveSheet();
    if (a.doc.frameW > 0) a.doc.cols = e.tex.width  / a.doc.frameW;
    if (a.doc.frameH > 0) a.doc.rows = e.tex.height / a.doc.frameH;
    a.doc.sheetPath = path;
    a.SetStatus(std::string("Loaded: ") + path);
}

void LoadSheet(AppState& a) { AddSheet(a, a.newSheetPathBuf); }

// =============================================================================
// INTERNAL HELPERS
// =============================================================================

namespace {

// Infer facing direction from clip name string
int DirFromClipName(const std::string& name)
{
    auto lo = name;
    std::transform(lo.begin(), lo.end(), lo.begin(), ::tolower);
    if (lo.find("left")  != std::string::npos) return DIR_LEFT;
    if (lo.find("up")    != std::string::npos) return DIR_UP;
    if (lo.find("down")  != std::string::npos) return DIR_DOWN;
    return DIR_RIGHT;
}

// Attachment offset for a direction
Vector2 DirOffset(const AppState& a, int dir)
{
    switch (dir)
    {
        case DIR_LEFT:  return { a.doc.offsetLeft_x,  a.doc.offsetLeft_y  };
        case DIR_UP:    return { a.doc.offsetUp_x,    a.doc.offsetUp_y    };
        case DIR_RIGHT: return { a.doc.offsetRight_x, a.doc.offsetRight_y };
        default:        return { a.doc.offsetDown_x,  a.doc.offsetDown_y  };
    }
}

// Active clip's current frame (col, row) + inferred direction
bool ActiveSpriteFrame(const AppState& a, int& col, int& row, int& dir)
{
    if (a.selectedClip >= 0 && a.selectedClip < (int)a.doc.clips.size())
    {
        const auto& clip = a.doc.clips[a.selectedClip];
        dir = DirFromClipName(clip.name);
        if (clip.frames.empty()) return false;
        int fi = (a.selectedFrameInClip >= 0 && a.selectedFrameInClip < (int)clip.frames.size())
                 ? a.selectedFrameInClip
                 : std::clamp(a.previewFrame, 0, (int)clip.frames.size() - 1);
        col = clip.frames[fi].sheetCol;
        row = clip.frames[fi].sheetRow;
        return true;
    }
    dir = DIR_DOWN; col = a.pickerCol; row = a.pickerRow;
    return a.sheetLoaded;
}

// Return texture for a given player part (falls back to active sheet)
Texture2D PartTex(const AppState& a, int partIdx)
{
    auto it = a.partSheetIndex.find(partIdx);
    int si = (it != a.partSheetIndex.end()) ? it->second : a.activePlayerSheet;
    if (si >= 0 && si < (int)a.playerSheets.size() && a.playerSheets[si].loaded)
        return a.playerSheets[si].tex;
    return a.playerSheetTex;
}

void AddPlayerSheet(AppState& a, const char* path)
{
    if (!path || path[0] == '\0') { a.SetStatus("FAILED: empty path"); return; }
    SheetEntry e{};
    snprintf(e.path, sizeof(e.path), "%s", path);
    e.tex    = LoadTexture(path);
    e.loaded = (e.tex.id > 0);
    if (!e.loaded) { a.SetStatus(std::string("FAILED: ") + path); return; }
    a.playerSheets.push_back(e);
    a.activePlayerSheet = (int)a.playerSheets.size() - 1;
    a.SyncActivePlayerSheet();
    a.SetStatus(std::string("Player sheet: ") + path);
}

// Draw centred frame from a sheet
void DrawFrameCentered(Texture2D tex, int col, int row, int fw, int fh,
                       float cx, float cy, float zoom, Color tint = WHITE)
{
    if (fw <= 0 || fh <= 0) return;
    Rectangle src = { (float)(col * fw), (float)(row * fh), (float)fw, (float)fh };
    Rectangle dst = { cx - fw * zoom * 0.5f, cy - fh * zoom * 0.5f, fw * zoom, fh * zoom };
    DrawTexturePro(tex, src, dst, { 0, 0 }, 0.0f, tint);
}

// Draw the player rig at (cx, cy) for a given direction
void DrawPlayerRig(const AppState& a, float cx, float cy, float zoom, int dir)
{
    if (!a.playerSheetLoaded || a.playerFrameW <= 0 || a.playerFrameH <= 0) return;

    std::string clip = a.ActiveClipName();
    std::vector<int> order;
    for (int i = 0; i < (int)a.playerRig.parts.size(); i++) order.push_back(i);
    std::stable_sort(order.begin(), order.end(), [&](int A, int B){
        return a.playerRig.parts[A].z < a.playerRig.parts[B].z;
    });

    for (int idx : order)
    {
        const PlayerBodyPart& p = a.playerRig.parts[idx];
        if (!p.visible) continue;
        int col = p.dirCol[dir], row = p.dirRow[dir];
        a.playerRig.ResolveFrame(idx, clip, col, row, dir);
        float spx = cx + p.offset.x * zoom;
        float spy = cy + p.offset.y * zoom;
        DrawFrameCentered(PartTex(a, idx), col, row, p.frameW, p.frameH, spx, spy, zoom);
    }
}

std::string ProjectSignature(const AppState& a)
{
    nlohmann::json root;
    root["svam"] = SvamToJson(a.doc);
    root["player"] = PlayerRigToJson(a);
    return root.dump();
}

std::string AutosavePath(const AppState& a)
{
    std::string base = !a.lastSavedPath.empty() ? a.lastSavedPath : std::string(a.saveModalBuf);
    size_t dot = base.rfind('.');
    if (dot == std::string::npos) return base + ".autosave.svam";
    return base.substr(0, dot) + ".autosave" + base.substr(dot);
}

void CopyPathToBuffers(AppState& a, const std::string& path)
{
    snprintf(a.saveModalBuf, sizeof(a.saveModalBuf), "%s", path.c_str());
    snprintf(a.loadPath, sizeof(a.loadPath), "%s", path.c_str());
}

void MarkClean(AppState& a, const std::string& path)
{
    a.lastSavedPath = path;
    a.lastCleanSignature = ProjectSignature(a);
    a.lastObservedSignature = a.lastCleanSignature;
    a.dirty = false;
    a.autosaveTimer = 0.0f;
    a.safetyInitialized = true;
    CopyPathToBuffers(a, path);
}

bool SaveProject(AppState& a, const std::string& path, bool markClean, const char* verb)
{
    bool sv = SaveSvam(path, a.doc);
    bool sp = sv && SavePlayerRig(path, a);

    if (sv && sp && markClean) MarkClean(a, path);

    if (sv)
        a.SetStatus(std::string(verb) + (sp ? " (with rig): " : " (rig failed): ") + path);
    else
        a.SetStatus(std::string(verb) + " FAILED.");

    return sv && sp;
}

bool LoadProject(AppState& a)
{
    std::string path = a.loadPath;
    if (LoadSvam(path, a.doc))
    {
        snprintf(a.newSheetPathBuf, sizeof(a.newSheetPathBuf), "%s", a.doc.sheetPath.c_str());
        if (!a.doc.sheetPath.empty()) AddSheet(a, a.doc.sheetPath.c_str());
        LoadPlayerRig(path, a);
        a.selectedClip = std::clamp(a.selectedClip, 0, std::max(0, (int)a.doc.clips.size() - 1));
        a.selectedFrameInClip = -1;
        a.previewFrame = 0;
        a.playerPreviewFrame = 0;
        a.previewTimer = 0.0f;
        a.playerPreviewTimer = 0.0f;
        MarkClean(a, path);
        a.SetStatus("Loaded: " + path);
        return true;
    }

    a.SetStatus("Load FAILED: " + path);
    return false;
}

} // namespace

// =============================================================================
// TOP BAR
// =============================================================================

void DrawTopBar(AppState& a, Vector2 mouse, float scrW)
{
    DrawRectangle(0, 0, (int)scrW, 44, PANEL2);
    DrawLine(0, 44, (int)scrW, 44, BORDER);
    DrawText("SPROUTVALE  //  SPRITE ANIMATOR", 12, 14, 14, ACCENT);

    // Tabs
    auto drawTab = [&](Rectangle r, const char* t, bool active, Color ac){
        DrawRectangleRec(r, active ? ColorAlpha(ac, 0.25f) : PANEL2);
        DrawRectangleLinesEx(r, 1, active ? ac : BORDER);
        DrawText(t, (int)(r.x + 10), (int)(r.y + 8), 11, TEXT);
    };
    Rectangle sheetTab  = { 340, 8, 120, 28 };
    Rectangle playerTab = { 468, 8, 120, 28 };
    drawTab(sheetTab,  "SPRITESHEET", a.tabs.active == Tabs::SPRITESHEET, ACCENT);
    drawTab(playerTab, "PLAYER",      a.tabs.active == Tabs::PLAYER,      ACCENT2);
    if (CheckCollisionPointRec(mouse, sheetTab)  && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) a.tabs.active = Tabs::SPRITESHEET;
    if (CheckCollisionPointRec(mouse, playerTab) && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) a.tabs.active = Tabs::PLAYER;

    // Right-side buttons
    float bx = scrW - 8, by = 8, bh = 28, bw = 90;
    auto mkBtn = [&](const char* lbl, float w) -> Button {
        bx -= w; Button b; b.rect = { bx, by, w, bh }; b.label = lbl;
        b.Update(mouse); bx -= 4; return b;
    };
    Button saveBtn = mkBtn("SAVE .svam", bw);
    Button loadBtn = mkBtn("LOAD .svam", bw);
    Button guideBtn = mkBtn(a.showGuides ? "[G] ON" : "[G] OFF", 64);
    Button gridBtn  = mkBtn(a.showGrid   ? "[R] ON" : "[R] OFF", 64);
    saveBtn.Draw(ACCENT);  loadBtn.Draw(ACCENT2);
    guideBtn.Draw();       gridBtn.Draw();

    if (saveBtn.pressed)  { a.saveModalOpen = true; a.saveModalActive = true; }
    if (loadBtn.pressed)
    {
        if (a.dirty) a.loadConfirmOpen = true;
        else LoadProject(a);
    }
    if (guideBtn.pressed || IsKeyPressed(KEY_G)) a.showGuides = !a.showGuides;
    if (gridBtn.pressed  || IsKeyPressed(KEY_R)) a.showGrid   = !a.showGrid;
}

// =============================================================================
// SAVE MODAL
// =============================================================================

void DrawSaveModal(AppState& a, Vector2 mouse)
{
    if (!a.saveModalOpen) return;
    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), ColorAlpha(BLACK, 0.55f));
    float mw = 420, mh = 130;
    float mx = GetScreenWidth()  * 0.5f - mw * 0.5f;
    float my = GetScreenHeight() * 0.5f - mh * 0.5f;
    DrawRectangle((int)mx, (int)my, (int)mw, (int)mh, PANEL);
    DrawRectangleLinesEx({ mx, my, mw, mh }, 1, ACCENT);
    DrawText("SAVE AS", (int)(mx + 12), (int)(my + 10), 13, ACCENT);

    Rectangle tf = { mx + 12, my + 38, mw - 24, 22 };
    if (CheckCollisionPointRec(mouse, tf) && IsMouseButtonPressed(MOUSE_LEFT_BUTTON))
        a.saveModalActive = true;
    TextField(tf.x, tf.y, tf.width, a.saveModalBuf, sizeof(a.saveModalBuf), a.saveModalActive, "File path");
    HandleTextInput(a.saveModalBuf, sizeof(a.saveModalBuf), a.saveModalActive, 253);

    float bw = 100, bh = 26, by = my + mh - bh - 12;
    Button ok  = { { mx + mw - bw * 2 - 16, by, bw, bh }, "SAVE"   };
    Button can = { { mx + mw - bw - 8,       by, bw, bh }, "CANCEL" };
    ok.Update(mouse);  ok.Draw(ACCENT);
    can.Update(mouse); can.Draw(RED_DIM);

    if (ok.pressed)
    {
        if (SaveProject(a, a.saveModalBuf, true, "Saved"))
            a.saveModalOpen = false;
    }
    if (can.pressed || IsKeyPressed(KEY_ESCAPE)) a.saveModalOpen = false;
}

void ResetDirtyState(AppState& a, const char* savedPath)
{
    MarkClean(a, savedPath ? std::string(savedPath) : std::string(a.saveModalBuf));
}

void UpdateSafety(AppState& a, float dt)
{
    std::string sig = ProjectSignature(a);
    if (!a.safetyInitialized)
    {
        a.lastCleanSignature = sig;
        a.lastObservedSignature = sig;
        a.lastSavedPath = a.saveModalBuf;
        a.safetyInitialized = true;
        return;
    }

    if (sig != a.lastObservedSignature)
    {
        a.lastObservedSignature = sig;
        a.dirty = (sig != a.lastCleanSignature);
        if (a.dirty) a.autosaveTimer = 0.0f;
    }

    if (!a.autosaveEnabled || !a.dirty) return;

    a.autosaveTimer += dt;
    if (a.autosaveTimer >= a.autosaveInterval)
    {
        a.autosaveTimer = 0.0f;
        SaveProject(a, AutosavePath(a), false, "Autosaved");
    }
}

void DrawConfirmModal(AppState& a, Vector2 mouse)
{
    if (!a.loadConfirmOpen && !a.exitConfirmOpen) return;

    bool isExit = a.exitConfirmOpen;
    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), ColorAlpha(BLACK, 0.58f));

    float mw = 470, mh = 150;
    float mx = GetScreenWidth()  * 0.5f - mw * 0.5f;
    float my = GetScreenHeight() * 0.5f - mh * 0.5f;
    DrawRectangle((int)mx, (int)my, (int)mw, (int)mh, PANEL);
    DrawRectangleLinesEx({ mx, my, mw, mh }, 1, RED_DIM);

    DrawText(isExit ? "UNSAVED CHANGES" : "LOAD WITHOUT SAVING?",
             (int)(mx + 14), (int)(my + 12), 13, RED_DIM);
    DrawText(isExit ? "Save before closing, discard changes, or cancel."
                    : "Save current work before loading another file?",
             (int)(mx + 14), (int)(my + 40), 11, TEXT);

    float bw = 118, bh = 28, by = my + mh - bh - 14;
    Button save = { { mx + 14, by, bw, bh }, "SAVE" };
    Button discard = { { mx + 14 + bw + 8, by, bw, bh }, "DISCARD" };
    Button cancel = { { mx + mw - bw - 14, by, bw, bh }, "CANCEL" };
    save.Update(mouse);    save.Draw(ACCENT);
    discard.Update(mouse); discard.Draw(RED_DIM);
    cancel.Update(mouse);  cancel.Draw();

    if (save.pressed)
    {
        bool saved = SaveProject(a, a.saveModalBuf, true, "Saved");
        if (saved)
        {
            if (isExit) a.quitRequested = true;
            else LoadProject(a);
            a.exitConfirmOpen = false;
            a.loadConfirmOpen = false;
        }
    }
    if (discard.pressed)
    {
        if (isExit) a.quitRequested = true;
        else LoadProject(a);
        a.exitConfirmOpen = false;
        a.loadConfirmOpen = false;
    }
    if (cancel.pressed || IsKeyPressed(KEY_ESCAPE))
    {
        a.exitConfirmOpen = false;
        a.loadConfirmOpen = false;
    }
}

// =============================================================================
// STATUS BAR
// =============================================================================

void DrawStatusBar(AppState& a, float scrW, float y)
{
    DrawRectangle(0, (int)y, (int)scrW, 28, PANEL2);
    DrawLine(0, (int)y, (int)scrW, (int)y, BORDER);
    std::string status = a.statusTimer > 0.0f ? a.statusMsg : "Ready.";
    if (a.dirty) status += "  * unsaved";
    DrawText(status.c_str(), 10, (int)(y + 8), 11, a.dirty ? ACCENT2 : DIM);
    char info[96];
    snprintf(info, sizeof(info), "Sheet: %dx%d   Frame: %d,%d   Zoom: %.1fx",
             a.doc.frameW, a.doc.frameH, a.pickerCol, a.pickerRow, a.canvasZoom);
    int tw = MeasureText(info, 11);
    DrawText(info, (int)(scrW - tw - 10), (int)(y + 8), 11, DIM);
}

// =============================================================================
// SHEET PANEL
// =============================================================================

void DrawSheetPanel(AppState& a, float x, float y, float w, float h, Vector2 mouse)
{
    DrawRectangle((int)x, (int)y, (int)w, (int)h, PANEL);
    DrawRectangleLinesEx({ x, y, w, h }, 1, BORDER);

    float iy = y + 6, pw = w - 16;

    // ── Sheet tabs ────────────────────────────────────────────────────────────
    Header("SPRITESHEET", x + 4, iy, w - 8); iy += 28;

    if (!a.sheets.empty())
    {
        const float xBW = 14.0f, gap = 3.0f;
        float tabW = std::min(72.0f, pw / (float)a.sheets.size());
        int removeIdx = -1;

        for (int i = 0; i < (int)a.sheets.size(); i++)
        {
            float tx = x + 8 + i * (tabW + gap);
            bool sel = (i == a.activeSheet);
            Rectangle tab = { tx, iy, tabW - xBW - 1, 20 };
            Rectangle xBtn = { tx + tabW - xBW, iy, xBW, 20 };
            bool hTab = CheckCollisionPointRec(mouse, tab);
            bool hX   = CheckCollisionPointRec(mouse, xBtn);

            DrawRectangleRec(tab,  sel ? ColorAlpha(ACCENT, 0.3f) : PANEL2);
            DrawRectangleLinesEx(tab, 1, sel ? ACCENT : BORDER);
            DrawRectangleRec(xBtn, hX ? ColorAlpha(RED_DIM, 0.35f) : PANEL2);
            DrawRectangleLinesEx(xBtn, 1, hX ? RED_DIM : BORDER);

            std::string p = a.sheets[i].path;
            auto sl = p.find_last_of("/\\");
            std::string nm = (sl != std::string::npos) ? p.substr(sl + 1) : p;
            if (nm.size() > 5) nm = nm.substr(0, 4) + "~";
            DrawText(nm.c_str(), (int)(tx + 3), (int)(iy + 5), 9, sel ? ACCENT : DIM);
            DrawText("x", (int)(xBtn.x + 3), (int)(xBtn.y + 5), 9, hX ? RED_DIM : DIM);

            if (hTab && IsMouseButtonPressed(MOUSE_LEFT_BUTTON))
            {
                a.activeSheet = i;
                a.SyncActiveSheet();
                if (a.doc.frameW > 0) a.doc.cols = a.sheetTex.width  / a.doc.frameW;
                if (a.doc.frameH > 0) a.doc.rows = a.sheetTex.height / a.doc.frameH;
            }
            if (hX && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) removeIdx = i;
        }
        iy += 26;
        if (removeIdx >= 0)
        {
            if (a.sheets[removeIdx].loaded) UnloadTexture(a.sheets[removeIdx].tex);
            a.sheets.erase(a.sheets.begin() + removeIdx);
            a.activeSheet = std::clamp(a.activeSheet, 0, std::max(0, (int)a.sheets.size() - 1));
            a.SyncActiveSheet();
        }
    }

    // ── Path input + load ─────────────────────────────────────────────────────
    {
        float plusW = 24;
        Rectangle pfR = { x + 8, iy, pw - plusW - 4, 22 };
        if (CheckCollisionPointRec(mouse, pfR) && IsMouseButtonPressed(MOUSE_LEFT_BUTTON))
            a.sheetPathActive = true;
        TextField(x + 8, iy, pw - plusW - 4, a.newSheetPathBuf, sizeof(a.newSheetPathBuf), a.sheetPathActive, "Path");
        HandleTextInput(a.newSheetPathBuf, sizeof(a.newSheetPathBuf), a.sheetPathActive, 253);
        Rectangle plusR = { x + 8 + pw - plusW, iy, plusW, 22 };
        bool plusHov = CheckCollisionPointRec(mouse, plusR);
        DrawRectangleRec(plusR, plusHov ? ColorAlpha(ACCENT, 0.25f) : PANEL2);
        DrawRectangleLinesEx(plusR, 1, plusHov ? ACCENT : BORDER);
        DrawText("+", (int)(plusR.x + 7), (int)(plusR.y + 4), 13, ACCENT);
        if (plusHov && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) AddSheet(a, a.newSheetPathBuf);
        iy += 36;
    }

    // ── Frame size ────────────────────────────────────────────────────────────
    Header("FRAME SIZE", x + 4, iy, w - 8); iy += 28;
    float hw = (pw - 8) * 0.5f;
    a.doc.frameW = IntField(x + 8,        iy, hw, a.doc.frameW, 8, 512, "W px", mouse);
    a.doc.frameH = IntField(x + 8 + hw + 8, iy, hw, a.doc.frameH, 8, 512, "H px", mouse);
    iy += 40;
    if (a.sheetLoaded && a.doc.frameW > 0 && a.doc.frameH > 0)
    {
        a.doc.cols = a.sheetTex.width  / a.doc.frameW;
        a.doc.rows = a.sheetTex.height / a.doc.frameH;
    }

    // ── Sheet preview ─────────────────────────────────────────────────────────
    Header("SHEET PREVIEW  (click=select  drag=place)", x + 4, iy, w - 8); iy += 26;

    float previewH = h - (iy - y) - 6;
    Rectangle previewArea = { x + 8, iy, pw, previewH };
    DrawCheckerboard(previewArea.x, previewArea.y, previewArea.width, previewArea.height);
    DrawRectangleLinesEx(previewArea, 1, BORDER);

    if (!a.sheetLoaded || a.doc.frameW <= 0 || a.doc.frameH <= 0)
    {
        DrawText("No sheet loaded", (int)(x + 8 + pw * 0.5f - 40), (int)(iy + previewH * 0.5f - 6), 11, DIM);
        return;
    }

    int cols = std::max(1, a.doc.cols), rows = std::max(1, a.doc.rows);
    float cellW = std::min(64.0f, pw / (float)cols);
    float cellH = cellW * ((float)a.doc.frameH / (float)a.doc.frameW);
    float totalH = rows * cellH;

    if (CheckCollisionPointRec(mouse, previewArea))
        a.sheetPreviewScroll.Update(GetMouseWheelMove(), totalH, previewH);
    else
        a.sheetPreviewScroll.Update(0, totalH, previewH);

    // Scrollbar
    if (totalH > previewH)
    {
        float sbX = x + 8 + pw - 6;
        float thumbH = std::max(16.0f, previewH * (previewH / totalH));
        float thumbY = iy + (a.sheetPreviewScroll.offsetY / a.sheetPreviewScroll.maxY) * (previewH - thumbH);
        DrawRectangle((int)sbX, (int)iy, 6, (int)previewH, { 18, 20, 26, 255 });
        DrawRectangle((int)sbX, (int)thumbY, 6, (int)thumbH, ColorAlpha(ACCENT, 0.5f));
    }

    float scrollY = a.sheetPreviewScroll.offsetY;
    BeginScissorMode((int)previewArea.x, (int)previewArea.y, (int)(previewArea.width - 6), (int)previewArea.height);

    for (int r = 0; r < rows; r++)
    {
        float cy2 = iy + r * cellH - scrollY;
        if (cy2 + cellH < iy || cy2 > iy + previewH) continue;
        for (int c = 0; c < cols; c++)
        {
            float cx2 = x + 8 + c * cellW;
            Rectangle cell = { cx2, cy2, cellW, cellH };
            Rectangle src  = { (float)(c * a.doc.frameW), (float)(r * a.doc.frameH),
                                (float)a.doc.frameW, (float)a.doc.frameH };
            DrawTexturePro(a.sheetTex, src, cell, { 0, 0 }, 0.0f, WHITE);
            bool isSel = (c == a.pickerCol && r == a.pickerRow);
            DrawRectangleLinesEx(cell, isSel ? 2.0f : 1.0f, isSel ? ACCENT : ColorAlpha(WHITE, 0.15f));
            char lbl[8]; snprintf(lbl, sizeof(lbl), "%d", r * cols + c);
            DrawText(lbl, (int)(cx2 + 2), (int)(cy2 + 2), 8, ColorAlpha(DIM, 0.8f));
        }
    }
    EndScissorMode();

    // Hover + click + drag
    if (CheckCollisionPointRec(mouse, previewArea))
    {
        float relY = mouse.y - iy + scrollY;
        int hc = std::clamp((int)((mouse.x - (x + 8)) / cellW), 0, cols - 1);
        int hr = std::clamp((int)(relY / cellH), 0, rows - 1);
        float hcx = x + 8 + hc * cellW, hcy = iy + hr * cellH - scrollY;
        if (hcy + cellH > iy && hcy < iy + previewH)
            DrawRectangleLinesEx({ hcx, hcy, cellW, cellH }, 1, ColorAlpha(WHITE, 0.35f));
        if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON))
        {
            a.pickerCol = hc; a.pickerRow = hr;
            a.draggingFrame  = true;
            a.dragSheetIndex = a.activeSheet;
            a.dragFrameCol   = hc; a.dragFrameRow = hr;
            a.dragPos        = mouse;
        }
    }
}

// =============================================================================
// CANVAS
// =============================================================================

void DrawCanvas(AppState& a, float cx, float cy, float cw, float ch)
{
    Vector2 mouse = GetMousePosition();
    bool mouseIn  = CheckCollisionPointRec(mouse, { cx, cy, cw, ch });

    DrawCheckerboard(cx, cy, cw, ch);

    if (IsMouseButtonDown(MOUSE_RIGHT_BUTTON) && mouseIn)
    {
        Vector2 d = GetMouseDelta();
        a.canvasOffset.x += d.x;
        a.canvasOffset.y += d.y;
    }

    float midX = cx + cw * 0.5f + a.canvasOffset.x;
    float midY = cy + ch * 0.5f + a.canvasOffset.y;

    BeginScissorMode((int)cx, (int)cy, (int)cw, (int)ch);

    if (a.showGuides)
    {
        DrawLine((int)midX, (int)cy, (int)midX, (int)(cy + ch), GUIDE);
        DrawLine((int)cx, (int)midY, (int)(cx + cw), (int)midY, GUIDE);
        DrawCircleLines((int)midX, (int)midY, 5, GUIDE);
        DrawText("origin", (int)(midX + 8), (int)(midY - 14), 9, GUIDE);
    }

    // Sort and draw scene entities by z
    std::vector<int> order;
    for (int i = 0; i < (int)a.sceneEntities.size(); i++) order.push_back(i);
    std::stable_sort(order.begin(), order.end(), [&](int A, int B){
        return a.sceneEntities[A].z < a.sceneEntities[B].z;
    });

    for (int idx : order)
    {
        SceneEntity& e = a.sceneEntities[idx];
        if (!e.visible) continue;

        float spx = midX + e.pos.x * a.canvasZoom;
        float spy  = midY + e.pos.y * a.canvasZoom;

        if (e.type == SceneEntity::PLAYER)
        {
            int dir = a.selectedClip >= 0 && a.selectedClip < (int)a.doc.clips.size()
                      ? DirFromClipName(a.doc.clips[a.selectedClip].name) : DIR_DOWN;
            // Draw attachment below/above player based on layer
            if (a.doc.layer < 0)
            {
                int col, row; int d2; if (ActiveSpriteFrame(a, col, row, d2))
                    DrawFrameCentered(a.sheetTex, col, row, a.doc.frameW, a.doc.frameH,
                                      spx + DirOffset(a, d2).x * a.canvasZoom,
                                      spy + DirOffset(a, d2).y * a.canvasZoom, a.canvasZoom);
            }
            DrawPlayerRig(a, spx, spy, a.canvasZoom, dir);
            if (a.doc.layer >= 0)
            {
                int col, row; int d2; if (ActiveSpriteFrame(a, col, row, d2))
                    DrawFrameCentered(a.sheetTex, col, row, a.doc.frameW, a.doc.frameH,
                                      spx + DirOffset(a, d2).x * a.canvasZoom,
                                      spy + DirOffset(a, d2).y * a.canvasZoom, a.canvasZoom);
            }

            float pw = a.playerFrameW * a.canvasZoom, ph = a.playerFrameH * a.canvasZoom;
            Rectangle dst = { spx - pw * 0.5f, spy - ph * 0.5f, pw, ph };
            bool sel = (a.selectedSceneEntity == idx);
            DrawRectangleLinesEx(dst, sel ? 2.0f : 1.0f, sel ? ACCENT2 : ColorAlpha(ACCENT2, 0.45f));
            if (!a.draggingFrame && mouseIn && CheckCollisionPointRec(mouse, dst) && IsMouseButtonPressed(MOUSE_LEFT_BUTTON))
                { a.selectedSceneEntity = idx; e.dragging = true; e.dragOffset = { mouse.x - spx, mouse.y - spy }; }
            if (e.dragging)
            {
                if (IsMouseButtonDown(MOUSE_LEFT_BUTTON))
                    { e.pos.x = (mouse.x - e.dragOffset.x - midX) / a.canvasZoom;
                      e.pos.y = (mouse.y - e.dragOffset.y - midY) / a.canvasZoom; }
                else e.dragging = false;
            }
            continue;
        }

        if (e.sheetIndex < 0 || e.sheetIndex >= (int)a.sheets.size()) continue;
        auto& sheet = a.sheets[e.sheetIndex];
        if (!sheet.loaded) continue;

        int fW = a.doc.frameW, fH = a.doc.frameH;
        float spw = fW * a.canvasZoom * e.scale.x, sph = fH * a.canvasZoom * e.scale.y;
        Rectangle dst = { spx - spw * 0.5f, spy - sph * 0.5f, spw, sph };
        Rectangle src = { (float)(e.col * fW), (float)(e.row * fH), (float)fW, (float)fH };
        DrawTexturePro(sheet.tex, src, dst, { 0, 0 }, e.rotation, WHITE);
        bool sel = (a.selectedSceneEntity == idx);
        DrawRectangleLinesEx(dst, sel ? 2.0f : 1.0f, sel ? ACCENT : ColorAlpha(ACCENT, 0.22f));
        if (!a.draggingFrame && mouseIn && CheckCollisionPointRec(mouse, dst) && IsMouseButtonPressed(MOUSE_LEFT_BUTTON))
            { a.selectedSceneEntity = idx; e.dragging = true; e.dragOffset = { mouse.x - spx, mouse.y - spy }; }
        if (e.dragging)
        {
            if (IsMouseButtonDown(MOUSE_LEFT_BUTTON))
                { e.pos.x = (mouse.x - e.dragOffset.x - midX) / a.canvasZoom;
                  e.pos.y = (mouse.y - e.dragOffset.y - midY) / a.canvasZoom; }
            else e.dragging = false;
        }
    }

    // Default origin preview (no player entity yet)
    bool hasPlayer = a.playerEntityIndex >= 0 && a.playerEntityIndex < (int)a.sceneEntities.size()
                     && a.sceneEntities[a.playerEntityIndex].type == SceneEntity::PLAYER;
    if (!hasPlayer)
    {
        int dir = a.selectedClip >= 0 && a.selectedClip < (int)a.doc.clips.size()
                  ? DirFromClipName(a.doc.clips[a.selectedClip].name) : DIR_DOWN;
        int col, row; int d2;
        if (a.doc.layer < 0 && ActiveSpriteFrame(a, col, row, d2))
            DrawFrameCentered(a.sheetTex, col, row, a.doc.frameW, a.doc.frameH,
                              midX + DirOffset(a, d2).x * a.canvasZoom,
                              midY + DirOffset(a, d2).y * a.canvasZoom, a.canvasZoom);
        DrawPlayerRig(a, midX, midY, a.canvasZoom, dir);
        if (a.doc.layer >= 0 && ActiveSpriteFrame(a, col, row, d2))
            DrawFrameCentered(a.sheetTex, col, row, a.doc.frameW, a.doc.frameH,
                              midX + DirOffset(a, d2).x * a.canvasZoom,
                              midY + DirOffset(a, d2).y * a.canvasZoom, a.canvasZoom);
    }

    // Drop frame into canvas
    if (a.draggingFrame && !IsMouseButtonDown(MOUSE_LEFT_BUTTON) && mouseIn)
    {
        SceneEntity e;
        e.type       = SceneEntity::SPRITE;
        e.sheetIndex = a.dragSheetIndex;
        e.col        = a.dragFrameCol;
        e.row        = a.dragFrameRow;
        e.pos        = { (mouse.x - midX) / a.canvasZoom, (mouse.y - midY) / a.canvasZoom };
        e.z          = (int)a.sceneEntities.size();
        a.sceneEntities.push_back(e);
        a.selectedSceneEntity = (int)a.sceneEntities.size() - 1;
        a.draggingFrame = false;
    }

    // Delete selected entity
    if (mouseIn && IsKeyPressed(KEY_DELETE) && a.selectedSceneEntity >= 0
        && a.selectedSceneEntity < (int)a.sceneEntities.size()
        && !a.sceneEntities[a.selectedSceneEntity].universalPlayer)
    {
        a.sceneEntities.erase(a.sceneEntities.begin() + a.selectedSceneEntity);
        if (a.playerEntityIndex >= (int)a.sceneEntities.size()) a.playerEntityIndex = -1;
        a.selectedSceneEntity = -1;
    }

    EndScissorMode();
    DrawText("drag sheet cells into viewport  •  DEL removes sprites",
             (int)(cx + 6), (int)(cy + ch - 14), 9, ColorAlpha(DIM, 0.55f));
}

// =============================================================================
// PROPERTIES PANEL
// =============================================================================

void DrawPropertiesPanel(AppState& a, float x, float y, float w, float h, Vector2 mouse)
{
    DrawRectangle((int)x, (int)y, (int)w, (int)h, PANEL);
    DrawRectangleLinesEx({ x, y, w, h }, 1, BORDER);

    float iy = y + 6, pw = w - 16, hw = pw * 0.5f - 4;

    // ── Offsets ───────────────────────────────────────────────────────────────
    Header("PLAYER ATTACHMENT", x + 4, iy, w - 8); iy += 30;
    auto offRow = [&](const char* la, const char* lb, float& vx, float& vy){
        vx = FloatField(x + 8,        iy, hw, vx, 1, -512, 512, la, mouse);
        vy = FloatField(x + 8 + hw + 8, iy, hw, vy, 1, -512, 512, lb, mouse);
        iy += 40;
    };
    offRow("Right X", "Right Y", a.doc.offsetRight_x, a.doc.offsetRight_y);
    offRow("Left X",  "Left Y",  a.doc.offsetLeft_x,  a.doc.offsetLeft_y);
    offRow("Up X",    "Up Y",    a.doc.offsetUp_x,    a.doc.offsetUp_y);
    offRow("Down X",  "Down Y",  a.doc.offsetDown_x,  a.doc.offsetDown_y);

    Header("DRAW LAYER", x + 4, iy, w - 8); iy += 30;
    a.doc.layer = IntField(x + 8, iy, pw, a.doc.layer, -5, 5, "Layer  (- = under  0 = same  + = over)", mouse);
    iy += 40;

    // ── Clip list ─────────────────────────────────────────────────────────────
    Header("ANIMATION CLIPS", x + 4, iy, w - 8); iy += 26;

    float remaining  = h - (iy - y) - 6;
    float clipEditH  = 220.0f;
    float listAreaH  = std::max(60.0f, remaining - clipEditH);
    float contentH   = (float)a.doc.clips.size() * 18.0f;

    Rectangle listR = { x + 8, iy, pw, listAreaH };
    DrawRectangleRec(listR, { 14, 15, 20, 255 });
    DrawRectangleLinesEx(listR, 1, BORDER);

    if (CheckCollisionPointRec(mouse, listR))
        a.clipScroll.Update(GetMouseWheelMove(), contentH, listAreaH);
    else
        a.clipScroll.Update(0, contentH, listAreaH);

    // Scrollbar
    if (contentH > listAreaH)
    {
        float sbX = x + 8 + pw - 10;
        float thumbH = std::max(20.0f, listAreaH * (listAreaH / contentH));
        float thumbY = iy + (a.clipScroll.offsetY / a.clipScroll.maxY) * (listAreaH - thumbH);
        DrawRectangle((int)sbX, (int)iy, 10, (int)listAreaH, { 20, 22, 28, 255 });
        DrawRectangle((int)sbX, (int)thumbY, 10, (int)thumbH, ColorAlpha(ACCENT, 0.4f));
    }

    BeginScissorMode((int)listR.x, (int)listR.y, (int)(listR.width - 10), (int)listR.height);
    float cly = iy + 4 - a.clipScroll.offsetY;
    for (int i = 0; i < (int)a.doc.clips.size(); i++)
    {
        bool sel = (i == a.selectedClip);
        Rectangle row = { x + 10, cly, pw - 14, 16 };
        if (cly + 16 >= iy && cly <= iy + listAreaH)
        {
            if (sel) DrawRectangleRec(row, SELECT);
            if (CheckCollisionPointRec(mouse, row) && IsMouseButtonPressed(MOUSE_LEFT_BUTTON))
                { a.selectedClip = i; a.selectedFrameInClip = -1; a.previewFrame = 0; a.previewTimer = 0.0f; }
            DrawText(a.doc.clips[i].name.c_str(), (int)(x + 14), (int)(cly + 1), 11, sel ? ACCENT : TEXT);
        }
        cly += 18;
    }
    EndScissorMode();
    iy += listAreaH + 4;

    float half = (pw - 4) * 0.5f;
    Button addClip    = { { x + 8,          iy, half, 22 }, "+ CLIP" };
    Button removeClip = { { x + 8 + half + 4, iy, half, 22 }, "- CLIP" };
    addClip.Update(mouse);    addClip.Draw(ACCENT);
    removeClip.Update(mouse); removeClip.Draw(RED_DIM);
    if (addClip.pressed)
    {
        SvamClip c; c.name = "clip_" + std::to_string(a.doc.clips.size());
        a.doc.clips.push_back(c);
        a.selectedClip = (int)a.doc.clips.size() - 1;
        a.selectedFrameInClip = -1;
    }
    if (removeClip.pressed && !a.doc.clips.empty())
    {
        a.selectedClip = std::clamp(a.selectedClip, 0, (int)a.doc.clips.size() - 1);
        a.doc.clips.erase(a.doc.clips.begin() + a.selectedClip);
        a.selectedClip = std::max(0, a.selectedClip - 1);
        a.selectedFrameInClip = -1;
    }
    iy += 28;

    if (a.selectedClip < 0 || a.selectedClip >= (int)a.doc.clips.size()) return;
    auto& clip = a.doc.clips[a.selectedClip];

    // ── Clip name ─────────────────────────────────────────────────────────────
    strncpy(a.clipNameBuf, clip.name.c_str(), sizeof(a.clipNameBuf) - 1);
    Rectangle nr = { x + 8, iy, pw, 22 };
    if (CheckCollisionPointRec(mouse, nr) && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) a.clipNameActive = true;
    TextField(x + 8, iy, pw, a.clipNameBuf, sizeof(a.clipNameBuf), a.clipNameActive, "Clip name");
    HandleTextInput(a.clipNameBuf, sizeof(a.clipNameBuf), a.clipNameActive, 62);
    clip.name = a.clipNameBuf;
    iy += 38;

    // Loop toggle
    bool lhov = CheckCollisionPointRec(mouse, { x + 8, iy, pw, 20 });
    if (lhov && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) clip.loop = !clip.loop;
    DrawRectangle((int)(x + 8), (int)iy, 14, 14, clip.loop ? ACCENT : PANEL2);
    DrawRectangleLinesEx({ x + 8, iy, 14, 14 }, 1, BORDER);
    DrawText("Loop", (int)(x + 26), (int)(iy + 1), 11, TEXT);
    iy += 22;

    // ── Frame list ────────────────────────────────────────────────────────────
    Header("FRAMES", x + 4, iy, w - 8); iy += 26;
    const float frameListH = 80.0f;
    Rectangle fla = { x + 8, iy, pw, frameListH };
    DrawRectangleRec(fla, { 14, 15, 20, 255 });
    DrawRectangleLinesEx(fla, 1, BORDER);
    BeginScissorMode((int)fla.x, (int)fla.y, (int)fla.width, (int)fla.height);
    float fly = iy + 4;
    for (int fi = 0; fi < (int)clip.frames.size(); fi++)
    {
        bool fsel = (fi == a.selectedFrameInClip);
        auto& fr = clip.frames[fi];
        Rectangle frow = { x + 10, fly, pw - 4, 16 };
        if (fsel) DrawRectangleRec(frow, SELECT);
        if (CheckCollisionPointRec(mouse, frow) && IsMouseButtonPressed(MOUSE_LEFT_BUTTON))
            a.selectedFrameInClip = fi;
        char fb[48]; snprintf(fb, sizeof(fb), "F%d  col:%d row:%d  %.2fs", fi, fr.sheetCol, fr.sheetRow, fr.duration);
        DrawText(fb, (int)(x + 14), (int)(fly + 1), 10, fsel ? ACCENT : TEXT);
        fly += 17;
    }
    EndScissorMode();
    iy += frameListH + 4;

    Button addFrame    = { { x + 8,          iy, half, 22 }, "+ FRAME" };
    Button removeFrame = { { x + 8 + half + 4, iy, half, 22 }, "- FRAME" };
    addFrame.Update(mouse);    addFrame.Draw(ACCENT);
    removeFrame.Update(mouse); removeFrame.Draw(RED_DIM);
    if (addFrame.pressed)
        { SvamFrame nf; nf.sheetCol = a.pickerCol; nf.sheetRow = a.pickerRow; clip.frames.push_back(nf); a.selectedFrameInClip = (int)clip.frames.size() - 1; }
    if (removeFrame.pressed && a.selectedFrameInClip >= 0 && a.selectedFrameInClip < (int)clip.frames.size())
        { clip.frames.erase(clip.frames.begin() + a.selectedFrameInClip); a.selectedFrameInClip = std::max(0, a.selectedFrameInClip - 1); }
    iy += 28;

    if (a.selectedFrameInClip < 0 || a.selectedFrameInClip >= (int)clip.frames.size()) return;
    auto& sf = clip.frames[a.selectedFrameInClip];

    sf.sheetCol = IntField(x + 8,        iy, hw, sf.sheetCol, 0, 512, "Col", mouse);
    sf.sheetRow = IntField(x + 8 + hw + 8, iy, hw, sf.sheetRow, 0, 512, "Row", mouse);
    iy += 40;
    sf.duration = FloatField(x + 8, iy, pw, sf.duration, 0.01f, 0.01f, 5.0f, "Duration (sec)", mouse);
    iy += 40;

    // ── Sound event ───────────────────────────────────────────────────────────
    Header("SOUND EVENT", x + 4, iy, w - 8); iy += 26;
    std::string existingSound;
    int soundIdx = -1;
    for (int si = 0; si < (int)a.doc.soundEvents.size(); si++)
    {
        auto& se = a.doc.soundEvents[si];
        if (se.clipName == clip.name && se.frameIndex == a.selectedFrameInClip)
            { existingSound = se.soundPath; soundIdx = si; break; }
    }
    DrawSoundWave(x + 8, iy, pw, 40, existingSound, !existingSound.empty());
    iy += 46;
    if (soundIdx >= 0) strncpy(a.soundPathBuf, existingSound.c_str(), sizeof(a.soundPathBuf) - 1);
    Rectangle spRect = { x + 8, iy, pw - 60, 22 };
    if (CheckCollisionPointRec(mouse, spRect) && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) a.soundPathActive = true;
    TextField(x + 8, iy, pw - 60, a.soundPathBuf, sizeof(a.soundPathBuf), a.soundPathActive, "Sound path (.wav/.ogg)");
    HandleTextInput(a.soundPathBuf, sizeof(a.soundPathBuf), a.soundPathActive);
    Button setSound = { { x + 8 + pw - 56, iy, 52, 22 }, "SET" };
    setSound.Update(mouse); setSound.Draw();
    if (setSound.pressed)
    {
        if (soundIdx >= 0) a.doc.soundEvents[soundIdx].soundPath = a.soundPathBuf;
        else a.doc.soundEvents.push_back({ clip.name, a.selectedFrameInClip, std::string(a.soundPathBuf), 1.0f });
    }
}

// =============================================================================
// TIMELINE
// =============================================================================

void DrawTimeline(AppState& a, float x, float y, float w, float h, Vector2 mouse, float dt)
{
    DrawRectangle((int)x, (int)y, (int)w, (int)h, PANEL);
    DrawRectangleLinesEx({ x, y, w, h }, 1, BORDER);
    if (a.doc.clips.empty()) return;

    int ci = std::clamp(a.selectedClip, 0, (int)a.doc.clips.size() - 1);
    auto& clip = a.doc.clips[ci];

    float bh = 24.0f, by = y + (h - bh) * 0.5f, ctrlX = x + 8;
    auto mkBtn = [&](const char* lbl, float bw) -> Button {
        Button b; b.rect = { ctrlX, by, bw, bh }; b.label = lbl;
        b.Update(mouse); ctrlX += bw + 4; return b;
    };
    Button playBtn = mkBtn(a.previewPlaying ? "PAUSE" : "PLAY", 64);
    Button stopBtn = mkBtn("STOP", 64);
    Button addBtn  = mkBtn("+", 28);
    playBtn.Draw(ACCENT); stopBtn.Draw(ACCENT2); addBtn.Draw(ACCENT);

    if (playBtn.pressed) a.previewPlaying = !a.previewPlaying;
    if (stopBtn.pressed) { a.previewPlaying = false; a.previewFrame = 0; a.previewTimer = 0.0f; }
    if (addBtn.pressed)
    {
        SvamFrame nf; nf.sheetCol = a.pickerCol; nf.sheetRow = a.pickerRow; nf.duration = 0.1f;
        clip.frames.push_back(nf);
        a.selectedFrameInClip = (int)clip.frames.size() - 1;
    }

    // Advance playback
    if (a.previewPlaying && !clip.frames.empty())
    {
        a.previewFrame = std::clamp(a.previewFrame, 0, (int)clip.frames.size() - 1);
        a.previewTimer += dt;
        float dur = clip.frames[a.previewFrame].duration;
        if (a.previewTimer >= dur)
        {
            a.previewTimer -= dur;
            a.previewFrame++;
            if (a.previewFrame >= (int)clip.frames.size())
                a.previewFrame = clip.loop ? 0 : (int)clip.frames.size() - 1;
        }
    }

    float tlX = ctrlX + 4, tlW = w - (tlX - x) - 8;
    if (clip.frames.empty())
    {
        DrawText("No frames — use + or drag from sheet", (int)(tlX + 8), (int)(by + 5), 11, DIM);
        if (a.draggingFrame && !IsMouseButtonDown(MOUSE_LEFT_BUTTON))
        {
            SvamFrame nf; nf.sheetCol = a.dragFrameCol; nf.sheetRow = a.dragFrameRow; nf.duration = 0.1f;
            clip.frames.push_back(nf); a.draggingFrame = false;
        }
        return;
    }

    float bkW = std::max(10.0f, tlW / (float)clip.frames.size());
    for (int fi = 0; fi < (int)clip.frames.size(); fi++)
    {
        float bkX = tlX + fi * bkW;
        bool sel  = (fi == a.previewFrame);
        Rectangle block = { bkX, y + 4, bkW - 2, h - 8 };
        bool hov = CheckCollisionPointRec(mouse, block);
        DrawRectangleRec(block, sel ? ColorAlpha(ACCENT, 0.35f) : hov ? HOVER : PANEL2);
        DrawRectangleLinesEx(block, 1, sel ? ACCENT : BORDER);

        // Thumbnail
        if (a.sheetLoaded && bkW >= 20)
        {
            auto& fr = clip.frames[fi];
            Rectangle src = { (float)(fr.sheetCol * a.doc.frameW), (float)(fr.sheetRow * a.doc.frameH),
                               (float)a.doc.frameW, (float)a.doc.frameH };
            float tsz = std::min(bkW - 4, h - 12);
            Rectangle dst = { bkX + (bkW - tsz) * 0.5f, y + 6, tsz, tsz };
            BeginScissorMode((int)block.x, (int)block.y, (int)block.width, (int)block.height);
            DrawTexturePro(a.sheetTex, src, dst, { 0, 0 }, 0.0f, WHITE);
            EndScissorMode();
        }
        char fn[8]; snprintf(fn, sizeof(fn), "%d", fi);
        DrawText(fn, (int)(bkX + 3), (int)(y + 5), 9, sel ? ACCENT : DIM);

        if (hov && IsMouseButtonPressed(MOUSE_LEFT_BUTTON))  { a.previewFrame = fi; a.previewTimer = 0.0f; }
        if (hov && IsMouseButtonPressed(MOUSE_RIGHT_BUTTON))
        {
            clip.frames.erase(clip.frames.begin() + fi);
            a.previewFrame = std::clamp(a.previewFrame, 0, std::max(0, (int)clip.frames.size() - 1));
            break;
        }
        for (auto& se : a.doc.soundEvents)
            if (se.clipName == clip.name && se.frameIndex == fi)
                DrawCircle((int)(bkX + bkW - 8), (int)(y + 10), 4, SOUND);
    }

    // Drop into timeline
    Rectangle timelineR = { tlX, y, tlW, h };
    if (a.draggingFrame && !IsMouseButtonDown(MOUSE_LEFT_BUTTON) && CheckCollisionPointRec(mouse, timelineR))
    {
        SvamFrame nf; nf.sheetCol = a.dragFrameCol; nf.sheetRow = a.dragFrameRow; nf.duration = 0.1f;
        clip.frames.push_back(nf);
        a.selectedFrameInClip = (int)clip.frames.size() - 1;
        a.draggingFrame = false;
    }
}

// =============================================================================
// PLAYER TAB
// =============================================================================

void DrawPlayerTab(AppState& a, Rectangle view, Vector2 mouse)
{
    const float LEFT_W     = 260.0f;
    const float RIGHT_W    = 300.0f;
    const float TIMELINE_H = 56.0f;

    float canvasX = view.x + LEFT_W;
    float canvasW = view.width - LEFT_W - RIGHT_W;
    float canvasY = view.y;
    float canvasH = view.height - TIMELINE_H;

    // Auto-sync direction from clip name unless user pinned
    if (!a.playerDirPinned && a.selectedClip >= 0 && a.selectedClip < (int)a.doc.clips.size())
        a.activePreviewDir = DirFromClipName(a.doc.clips[a.selectedClip].name);

    // ── LEFT: sheet picker ────────────────────────────────────────────────────
    {
        float px = view.x, py = view.y, pw = LEFT_W - 16;
        DrawRectangle((int)px, (int)py, (int)LEFT_W, (int)view.height, PANEL);
        DrawRectangleLinesEx({ px, py, LEFT_W, view.height }, 1, BORDER);
        float ix = px + 8, iy = py + 6;

        Header("PLAYER SHEETS", ix - 4, iy, LEFT_W - 4); iy += 28;

        if (!a.playerSheets.empty())
        {
            float xBW = 14.0f, tgap = 3.0f;
            float tabW = std::min(72.0f, pw / (float)a.playerSheets.size());
            int removeIdx = -1;
            for (int i = 0; i < (int)a.playerSheets.size(); i++)
            {
                float tx = ix + i * (tabW + tgap);
                bool sel = (i == a.activePlayerSheet);
                Rectangle tab = { tx, iy, tabW - xBW - 1, 20 };
                Rectangle xB  = { tx + tabW - xBW, iy, xBW, 20 };
                bool hT = CheckCollisionPointRec(mouse, tab), hX = CheckCollisionPointRec(mouse, xB);
                DrawRectangleRec(tab, sel ? ColorAlpha(ACCENT2, 0.3f) : PANEL2);
                DrawRectangleLinesEx(tab, 1, sel ? ACCENT2 : BORDER);
                DrawRectangleRec(xB, hX ? ColorAlpha(RED_DIM, 0.35f) : PANEL2);
                DrawRectangleLinesEx(xB, 1, hX ? RED_DIM : BORDER);
                std::string p = a.playerSheets[i].path;
                auto sl = p.find_last_of("/\\");
                std::string nm = (sl != std::string::npos) ? p.substr(sl + 1) : p;
                if (nm.size() > 5) nm = nm.substr(0, 4) + "~";
                DrawText(nm.c_str(), (int)(tx + 3), (int)(iy + 5), 9, sel ? ACCENT2 : DIM);
                DrawText("x", (int)(xB.x + 3), (int)(xB.y + 5), 9, hX ? RED_DIM : DIM);
                if (hT && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) { a.activePlayerSheet = i; a.SyncActivePlayerSheet(); }
                if (hX && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) removeIdx = i;
            }
            iy += 26;
            if (removeIdx >= 0)
            {
                if (a.playerSheets[removeIdx].loaded) UnloadTexture(a.playerSheets[removeIdx].tex);
                a.playerSheets.erase(a.playerSheets.begin() + removeIdx);
                a.activePlayerSheet = std::clamp(a.activePlayerSheet, 0, std::max(0, (int)a.playerSheets.size() - 1));
                a.SyncActivePlayerSheet();
            }
        }

        // Path + load
        {
            float plusW = 24;
            Rectangle pfR = { ix, iy, pw - plusW - 4, 22 };
            if (CheckCollisionPointRec(mouse, pfR) && IsMouseButtonPressed(MOUSE_LEFT_BUTTON))
                a.playerSheetPathActive = true;
            if (!CheckCollisionPointRec(mouse, pfR) && IsMouseButtonPressed(MOUSE_LEFT_BUTTON))
                a.playerSheetPathActive = false;
            TextField(ix, iy, pw - plusW - 4, a.newPlayerSheetPathBuf, sizeof(a.newPlayerSheetPathBuf), a.playerSheetPathActive, "Path");
            HandleTextInput(a.newPlayerSheetPathBuf, sizeof(a.newPlayerSheetPathBuf), a.playerSheetPathActive, 253);
            Rectangle plusR = { ix + pw - plusW, iy, plusW, 22 };
            bool ph = CheckCollisionPointRec(mouse, plusR);
            DrawRectangleRec(plusR, ph ? ColorAlpha(ACCENT2, 0.25f) : PANEL2);
            DrawRectangleLinesEx(plusR, 1, ph ? ACCENT2 : BORDER);
            DrawText("+", (int)(plusR.x + 7), (int)(plusR.y + 4), 13, ACCENT2);
            if (ph && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) AddPlayerSheet(a, a.newPlayerSheetPathBuf);
            iy += 36;
        }

        Header("FRAME SIZE", ix - 4, iy, LEFT_W - 4); iy += 28;
        float hw = (pw - 8) * 0.5f;
        a.playerFrameW = IntField(ix,         iy, hw, a.playerFrameW, 1, 512, "W px", mouse);
        a.playerFrameH = IntField(ix + hw + 8, iy, hw, a.playerFrameH, 1, 512, "H px", mouse);
        iy += 40;

        // Sheet grid (per-direction rows)
        Header("FRAMES  (click=pick  drag=add)", ix - 4, iy, LEFT_W - 4); iy += 26;
        float previewH = view.height - TIMELINE_H - (iy - py) - 6;
        Rectangle scrollOuter = { ix, iy, pw, previewH };
        DrawRectangleLinesEx(scrollOuter, 1, BORDER);

        static bool s_exp[4] = { true, true, true, true };
        static const int kDirSheetRow[4] = { 0, 1, 2, 3 };

        float totalCH = 0;
        if (a.playerSheetLoaded && a.playerFrameW > 0 && a.playerFrameH > 0)
        {
            int pcols = std::max(1, a.playerSheetTex.width / a.playerFrameW);
            float cellW = std::min(56.0f, pw / (float)pcols);
            float cellH = cellW * ((float)a.playerFrameH / (float)a.playerFrameW);
            for (int d = 0; d < 4; d++) totalCH += 22 + (s_exp[d] ? cellH + 4 : 0) + 2;
        }
        else totalCH = previewH;

        if (CheckCollisionPointRec(mouse, scrollOuter))
            a.playerSheetPreviewScroll.Update(GetMouseWheelMove(), totalCH, previewH);
        else
            a.playerSheetPreviewScroll.Update(0, totalCH, previewH);

        float scrollY = a.playerSheetPreviewScroll.offsetY;
        if (totalCH > previewH)
        {
            float sbX = ix + pw - 6;
            float tH = std::max(16.0f, previewH * (previewH / totalCH));
            float tY = iy + (scrollY / std::max(1.0f, a.playerSheetPreviewScroll.maxY)) * (previewH - tH);
            DrawRectangle((int)sbX, (int)iy, 6, (int)previewH, { 18, 20, 26, 255 });
            DrawRectangle((int)sbX, (int)tY, 6, (int)tH, ColorAlpha(ACCENT2, 0.5f));
        }

        BeginScissorMode((int)scrollOuter.x, (int)scrollOuter.y, (int)(scrollOuter.width - 6), (int)scrollOuter.height);
        float fy = iy - scrollY;

        if (a.playerSheetLoaded && a.playerFrameW > 0 && a.playerFrameH > 0)
        {
            int pcols = std::max(1, a.playerSheetTex.width / a.playerFrameW);
            int prows = std::max(1, a.playerSheetTex.height / a.playerFrameH);
            float cellW = std::min(56.0f, pw / (float)pcols);
            float cellH = cellW * ((float)a.playerFrameH / (float)a.playerFrameW);

            for (int d = 0; d < 4; d++)
            {
                bool isActive = (d == a.activePreviewDir);
                Rectangle hdr = { ix, fy, pw - 6, 20 };
                DrawRectangleRec(hdr, isActive ? ColorAlpha(ACCENT2, 0.25f) : PANEL2);
                DrawRectangleLinesEx(hdr, 1, isActive ? ACCENT2 : BORDER);
                DrawText(s_exp[d] ? "v" : ">", (int)(ix + 4), (int)(fy + 5), 9, isActive ? ACCENT2 : DIM);
                char dh[32]; snprintf(dh, sizeof(dh), "%s  (row %d)", kDirLabel[d], kDirSheetRow[d]);
                DrawText(dh, (int)(ix + 18), (int)(fy + 5), 9, isActive ? ACCENT2 : TEXT);
                if (CheckCollisionPointRec(mouse, hdr) && IsMouseButtonPressed(MOUSE_LEFT_BUTTON))
                    { s_exp[d] = !s_exp[d]; a.activePreviewDir = d; a.playerDirPinned = true; }
                fy += 22;
                if (!s_exp[d]) continue;

                int sheetRow = kDirSheetRow[d];
                if (sheetRow >= prows) { DrawText("row OOB", (int)(ix + 4), (int)(fy + 2), 8, RED_DIM); fy += cellH + 6; continue; }
                for (int c = 0; c < pcols; c++)
                {
                    Rectangle cell = { ix + c * cellW, fy, cellW, cellH };
                    if (fy + cellH > iy && fy < iy + previewH)
                    {
                        Rectangle src = { (float)(c * a.playerFrameW), (float)(sheetRow * a.playerFrameH),
                                           (float)a.playerFrameW, (float)a.playerFrameH };
                        DrawTexturePro(a.playerSheetTex, src, cell, { 0, 0 }, 0.0f, WHITE);
                        bool isSel = (c == a.playerPickerCol && d == a.activePreviewDir && sheetRow == a.playerPickerRow);
                        DrawRectangleLinesEx(cell, isSel ? 2.0f : 1.0f, isSel ? ACCENT2 : ColorAlpha(WHITE, 0.12f));
                        char lbl[8]; snprintf(lbl, sizeof(lbl), "%d", c);
                        DrawText(lbl, (int)(cell.x + 2), (int)(fy + 2), 8, ColorAlpha(DIM, 0.7f));

                        Rectangle visArea = { scrollOuter.x, scrollOuter.y, scrollOuter.width - 6, scrollOuter.height };
                        if (CheckCollisionPointRec(mouse, visArea) && CheckCollisionPointRec(mouse, cell))
                        {
                            DrawRectangleLinesEx(cell, 1, ColorAlpha(WHITE, 0.4f));
                            if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON))
                                { a.playerPickerCol = c; a.playerPickerRow = sheetRow; a.activePreviewDir = d; a.playerDirPinned = true; }
                            if (IsMouseButtonDown(MOUSE_LEFT_BUTTON) && !a.draggingPlayerFrame)
                                { a.draggingPlayerFrame = true; a.playerPickerCol = c; a.playerPickerRow = sheetRow; a.activePreviewDir = d; a.playerDirPinned = true; a.playerDragPos = mouse; }
                        }
                    }
                }
                fy += cellH + 6;
            }
        }
        else
        {
            int tw = MeasureText("No sheet loaded", 11);
            DrawText("No sheet loaded", (int)(ix + pw * 0.5f - tw * 0.5f), (int)(iy + previewH * 0.5f - 6), 11, DIM);
        }
        EndScissorMode();
    }

    // ── CENTRE: canvas ────────────────────────────────────────────────────────
    {
        DrawCheckerboard(canvasX, canvasY, canvasW, canvasH);
        Rectangle canvasR = { canvasX, canvasY, canvasW, canvasH };
        if (IsMouseButtonDown(MOUSE_RIGHT_BUTTON) && CheckCollisionPointRec(mouse, canvasR))
            { Vector2 d = GetMouseDelta(); a.playerCanvasOffset.x += d.x; a.playerCanvasOffset.y += d.y; }
        if (CheckCollisionPointRec(mouse, canvasR))
            a.playerCanvasZoom = std::clamp(a.playerCanvasZoom + GetMouseWheelMove() * 0.15f, 0.15f, 10.0f);

        float midX = canvasX + canvasW * 0.5f + a.playerCanvasOffset.x;
        float midY = canvasY + canvasH * 0.5f + a.playerCanvasOffset.y;

        BeginScissorMode((int)canvasX, (int)canvasY, (int)canvasW, (int)canvasH);
        DrawLine((int)midX, (int)canvasY, (int)midX, (int)(canvasY + canvasH), GUIDE);
        DrawLine((int)canvasX, (int)midY, (int)(canvasX + canvasW), (int)midY, GUIDE);
        DrawCircleLines((int)midX, (int)midY, 5, GUIDE);
        char dbuf[24]; snprintf(dbuf, sizeof(dbuf), "DIR: %s", kDirLabel[a.activePreviewDir]);
        DrawText(dbuf, (int)(canvasX + 8), (int)(canvasY + 8), 10, ColorAlpha(ACCENT2, 0.8f));

        std::string activeClip = a.ActiveClipName();
        std::vector<int> porder;
        for (int i = 0; i < (int)a.playerRig.parts.size(); i++) porder.push_back(i);
        std::stable_sort(porder.begin(), porder.end(), [&](int A, int B){
            return a.playerRig.parts[A].z < a.playerRig.parts[B].z;
        });

        for (int idx : porder)
        {
            PlayerBodyPart& p = a.playerRig.parts[idx];
            if (!p.visible || !a.playerSheetLoaded) continue;

            int dc = p.dirCol[a.activePreviewDir], dr = p.dirRow[a.activePreviewDir];
            a.playerRig.ResolveFrame(idx, activeClip, dc, dr, a.activePreviewDir);

            if ((a.playerPreviewPlaying || a.playerPreviewFrame > 0) && a.playerFrameW > 0)
            {
                int pcols = std::max(1, a.playerSheetTex.width / a.playerFrameW);
                dc = (dc + a.playerPreviewFrame) % pcols;
            }

            float fw = p.frameW * a.playerCanvasZoom, fh = p.frameH * a.playerCanvasZoom;
            float spx = midX + p.offset.x * a.playerCanvasZoom;
            float spy  = midY + p.offset.y * a.playerCanvasZoom;
            Rectangle src = { (float)(dc * p.frameW), (float)(dr * p.frameH), (float)p.frameW, (float)p.frameH };
            Rectangle dst = { spx - fw * 0.5f, spy - fh * 0.5f, fw, fh };
            DrawTexturePro(PartTex(a, idx), src, dst, { 0, 0 }, 0.0f, WHITE);

            bool sel = (a.playerRig.selectedPart == idx);
            DrawRectangleLinesEx(dst, sel ? 2.0f : 1.0f, sel ? ACCENT2 : ColorAlpha(ACCENT2, 0.22f));
            DrawText(p.name, (int)(dst.x + 2), (int)(dst.y + 2), 8, sel ? ACCENT2 : ColorAlpha(DIM, 0.6f));

            if (!a.draggingPlayerFrame && CheckCollisionPointRec(mouse, canvasR) && CheckCollisionPointRec(mouse, dst) && IsMouseButtonPressed(MOUSE_LEFT_BUTTON))
                { a.playerRig.selectedPart = idx; p.dragging = true; p.dragOffset = { mouse.x - spx, mouse.y - spy }; }
            if (p.dragging)
            {
                if (IsMouseButtonDown(MOUSE_LEFT_BUTTON))
                    { p.offset.x = (mouse.x - p.dragOffset.x - midX) / a.playerCanvasZoom;
                      p.offset.y = (mouse.y - p.dragOffset.y - midY) / a.playerCanvasZoom; }
                else p.dragging = false;
            }
        }

        // Drop → new part
        if (a.draggingPlayerFrame && !IsMouseButtonDown(MOUSE_LEFT_BUTTON) && CheckCollisionPointRec(mouse, canvasR) && a.playerSheetLoaded)
        {
            PlayerBodyPart np;
            snprintf(np.name, sizeof(np.name), "part_%d", (int)a.playerRig.parts.size());
            for (int d = 0; d < 4; d++) { np.dirCol[d] = a.playerPickerCol; np.dirRow[d] = a.playerPickerRow; }
            np.frameW = a.playerFrameW; np.frameH = a.playerFrameH;
            np.offset  = { (mouse.x - midX) / a.playerCanvasZoom, (mouse.y - midY) / a.playerCanvasZoom };
            np.z       = (int)a.playerRig.parts.size();
            int newIdx = (int)a.playerRig.parts.size();
            a.partSheetIndex[newIdx] = a.activePlayerSheet;
            a.playerRig.AddPart(np);
            a.playerRig.selectedPart = (int)a.playerRig.parts.size() - 1;
            a.draggingPlayerFrame = false;
            a.SetStatus(std::string("Added part: ") + np.name);
        }
        if (CheckCollisionPointRec(mouse, canvasR) && IsKeyPressed(KEY_DELETE) && a.playerRig.selectedPart >= 0)
            a.playerRig.RemovePart(a.playerRig.selectedPart);

        EndScissorMode();
        DrawText("RMB pan  Scroll zoom  LMB drag  Drag cell=add part  DEL remove",
                 (int)(canvasX + 6), (int)(canvasY + canvasH - 14), 9, ColorAlpha(DIM, 0.45f));
    }

    // ── PLAYER TIMELINE ───────────────────────────────────────────────────────
    {
        float tx = view.x + LEFT_W, ty = view.y + view.height - TIMELINE_H, tw = canvasW;
        DrawRectangle((int)tx, (int)ty, (int)tw, (int)TIMELINE_H, PANEL);
        DrawRectangleLinesEx({ tx, ty, tw, TIMELINE_H }, 1, BORDER);

        float bh = 26.0f, by = ty + (TIMELINE_H - bh) * 0.5f, ctrlX = tx + 8;
        auto mkBtn = [&](const char* lbl, float bw) -> Button {
            Button b; b.rect = { ctrlX, by, bw, bh }; b.label = lbl;
            b.Update(mouse); ctrlX += bw + 4; return b;
        };
        Button playBtn = mkBtn(a.playerPreviewPlaying ? "PAUSE" : "PLAY", 52);
        Button stopBtn = mkBtn("STOP", 52);
        playBtn.Draw(ACCENT2); stopBtn.Draw(ACCENT);
        if (playBtn.pressed) a.playerPreviewPlaying = !a.playerPreviewPlaying;
        if (stopBtn.pressed) { a.playerPreviewPlaying = false; a.playerPreviewFrame = 0; a.playerPreviewTimer = 0.0f; }

        // Separator + direction buttons
        DrawLine((int)(ctrlX + 3), (int)(ty + 6), (int)(ctrlX + 3), (int)(ty + TIMELINE_H - 6), BORDER);
        ctrlX += 8;
        DrawText("DIR", (int)ctrlX, (int)(by + 7), 9, DIM); ctrlX += 24;
        for (int d = 0; d < 4; d++)
        {
            bool isAct = (a.activePreviewDir == d);
            Rectangle dr = { ctrlX, by, 22, bh };
            bool hov = CheckCollisionPointRec(mouse, dr);
            DrawRectangleRec(dr, isAct ? ColorAlpha(ACCENT2, 0.5f) : hov ? ColorAlpha(ACCENT2, 0.15f) : PANEL2);
            DrawRectangleLinesEx(dr, 1, isAct ? ACCENT2 : BORDER);
            int lw = MeasureText(kDirShort[d], 10);
            DrawText(kDirShort[d], (int)(dr.x + dr.width * 0.5f - lw * 0.5f), (int)(dr.y + dr.height * 0.5f - 5), 10, isAct ? ACCENT2 : DIM);
            if (hov && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) { a.activePreviewDir = d; a.playerDirPinned = true; }
            ctrlX += 24;
        }
        // AUTO button
        {
            bool isAuto = !a.playerDirPinned;
            Rectangle autoR = { ctrlX, by, 36, bh };
            bool hov = CheckCollisionPointRec(mouse, autoR);
            DrawRectangleRec(autoR, isAuto ? ColorAlpha(ACCENT, 0.4f) : hov ? ColorAlpha(ACCENT, 0.12f) : PANEL2);
            DrawRectangleLinesEx(autoR, 1, isAuto ? ACCENT : BORDER);
            int aw = MeasureText("AUTO", 9);
            DrawText("AUTO", (int)(autoR.x + autoR.width * 0.5f - aw * 0.5f), (int)(autoR.y + autoR.height * 0.5f - 4), 9, isAuto ? ACCENT : DIM);
            if (hov && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) a.playerDirPinned = false;
            ctrlX += 40;
        }

        // Playback advance
        if (a.playerPreviewPlaying && !a.doc.clips.empty() &&
            a.selectedClip >= 0 && a.selectedClip < (int)a.doc.clips.size())
        {
            auto& cl = a.doc.clips[a.selectedClip];
            if (!cl.frames.empty())
            {
                a.playerPreviewFrame = std::clamp(a.playerPreviewFrame, 0, (int)cl.frames.size() - 1);
                a.playerPreviewTimer += GetFrameTime();
                float dur = cl.frames[a.playerPreviewFrame].duration;
                if (a.playerPreviewTimer >= dur)
                {
                    a.playerPreviewTimer -= dur;
                    a.playerPreviewFrame++;
                    if (a.playerPreviewFrame >= (int)cl.frames.size())
                        a.playerPreviewFrame = cl.loop ? 0 : (int)cl.frames.size() - 1;
                }
            }
        }

        // Frame blocks
        float tlX = ctrlX + 4, tlW = tw - (tlX - tx) - 8;
        bool hasClip = !a.doc.clips.empty() &&
                       a.selectedClip >= 0 && a.selectedClip < (int)a.doc.clips.size();
        if (hasClip)
        {
            auto& cl = a.doc.clips[a.selectedClip];
            if (!cl.frames.empty())
            {
                float bkW = std::max(10.0f, tlW / (float)cl.frames.size());
                for (int fi = 0; fi < (int)cl.frames.size(); fi++)
                {
                    float bkX = tlX + fi * bkW;
                    bool fsel = (fi == a.playerPreviewFrame);
                    Rectangle block = { bkX, ty + 4, bkW - 2, TIMELINE_H - 8 };
                    bool hov = CheckCollisionPointRec(mouse, block);
                    DrawRectangleRec(block, fsel ? ColorAlpha(ACCENT2, 0.35f) : hov ? HOVER : PANEL2);
                    DrawRectangleLinesEx(block, 1, fsel ? ACCENT2 : BORDER);
                    char fn[6]; snprintf(fn, sizeof(fn), "%d", fi);
                    DrawText(fn, (int)(bkX + 3), (int)(ty + 5), 9, fsel ? ACCENT2 : DIM);
                    if (hov && IsMouseButtonPressed(MOUSE_LEFT_BUTTON))  { a.playerPreviewFrame = fi; a.playerPreviewTimer = 0.0f; }
                    if (hov && IsMouseButtonPressed(MOUSE_RIGHT_BUTTON))
                    {
                        cl.frames.erase(cl.frames.begin() + fi);
                        a.playerPreviewFrame = std::clamp(a.playerPreviewFrame, 0, std::max(0, (int)cl.frames.size() - 1));
                        break;
                    }
                }
            }
            char clabel[80];
            snprintf(clabel, sizeof(clabel), "Clip: %s", cl.name.c_str());
            DrawText(clabel, (int)(tx + 8), (int)(ty + 3), 9, ColorAlpha(ACCENT2, 0.7f));
        }

        // Drop player frame into timeline
        Rectangle timelineDropR = { tlX, ty, tlW, TIMELINE_H };
        if (a.draggingPlayerFrame && !IsMouseButtonDown(MOUSE_LEFT_BUTTON) && CheckCollisionPointRec(mouse, timelineDropR)
            && hasClip)
        {
            SvamFrame nf; nf.sheetCol = a.playerPickerCol; nf.sheetRow = a.playerPickerRow; nf.duration = 0.1f;
            a.doc.clips[a.selectedClip].frames.push_back(nf);
            a.selectedFrameInClip = (int)a.doc.clips[a.selectedClip].frames.size() - 1;
            a.draggingPlayerFrame = false;
            a.SetStatus("Frame added to clip");
        }
        if (a.draggingPlayerFrame && CheckCollisionPointRec(mouse, timelineDropR))
            DrawRectangleLinesEx(timelineDropR, 2, ColorAlpha(ACCENT2, 0.7f));
    }

    // ── RIGHT: parts inspector ────────────────────────────────────────────────
    {
        float rx = view.x + LEFT_W + canvasW, ry = view.y, rw = RIGHT_W;
        DrawRectangle((int)rx, (int)ry, (int)rw, (int)view.height, PANEL);
        DrawRectangleLinesEx({ rx, ry, rw, view.height }, 1, BORDER);
        float ix = rx + 8, iy = ry + 6, pw = rw - 16, hw = (pw - 8) * 0.5f;

        Header("BODY PARTS", ix - 4, iy, rw - 4); iy += 26;
        {
            float bw2 = (pw - 4) * 0.5f;
            Button addPart = { { ix,          iy, bw2, 22 }, "+ PART" };
            Button remPart = { { ix + bw2 + 4, iy, bw2, 22 }, "- PART" };
            addPart.Update(mouse); addPart.Draw(ACCENT2);
            remPart.Update(mouse); remPart.Draw(RED_DIM);
            if (addPart.pressed && a.playerSheetLoaded)
            {
                PlayerBodyPart np;
                snprintf(np.name, sizeof(np.name), "part_%d", (int)a.playerRig.parts.size());
                for (int d = 0; d < 4; d++) { np.dirCol[d] = a.playerPickerCol; np.dirRow[d] = a.playerPickerRow; }
                np.frameW = a.playerFrameW; np.frameH = a.playerFrameH;
                np.z = (int)a.playerRig.parts.size();
                int ni = (int)a.playerRig.parts.size();
                a.partSheetIndex[ni] = a.activePlayerSheet;
                a.playerRig.AddPart(np);
                a.playerRig.selectedPart = (int)a.playerRig.parts.size() - 1;
            }
            if (remPart.pressed && a.playerRig.selectedPart >= 0) a.playerRig.RemovePart(a.playerRig.selectedPart);
            iy += 28;
        }

        // Part list
        float listH = std::max(40.0f, std::min(110.0f, (float)a.playerRig.parts.size() * 18.0f + 4));
        Rectangle listR = { ix, iy, pw, listH };
        DrawRectangleRec(listR, { 14, 15, 20, 255 }); DrawRectangleLinesEx(listR, 1, BORDER);
        {
            float cH = (float)a.playerRig.parts.size() * 18.0f;
            if (CheckCollisionPointRec(mouse, listR)) a.partListScroll.Update(GetMouseWheelMove(), cH, listH);
            else a.partListScroll.Update(0, cH, listH);
            BeginScissorMode((int)listR.x, (int)listR.y, (int)listR.width, (int)listR.height);
            float ly = iy + 4 - a.partListScroll.offsetY;
            for (int i = 0; i < (int)a.playerRig.parts.size(); i++)
            {
                bool sel = (i == a.playerRig.selectedPart);
                Rectangle row = { ix + 2, ly, pw - 4, 16 };
                if (sel) DrawRectangleRec(row, SELECT);
                if (CheckCollisionPointRec(mouse, row) && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) a.playerRig.selectedPart = i;
                DrawCircle((int)(ix + 8), (int)(ly + 8), 4, a.playerRig.parts[i].visible ? ACCENT2 : DIM);
                DrawText(a.playerRig.parts[i].name, (int)(ix + 18), (int)(ly + 2), 11, sel ? ACCENT2 : TEXT);
                ly += 18;
            }
            EndScissorMode();
        }
        iy += listH + 6;

        int selIdx = a.playerRig.selectedPart;
        if (selIdx < 0 || selIdx >= (int)a.playerRig.parts.size())
        {
            DrawText("No part selected", (int)ix, (int)iy, 10, DIM);
            return;
        }
        PlayerBodyPart& part = a.playerRig.parts[selIdx];

        Header("PART INSPECTOR", ix - 4, iy, rw - 4); iy += 28;

        // Name + thumbnail
        {
            static bool nameActive = false;
            static char nameBuf[32] = {};
            strncpy(nameBuf, part.name, 31);
            Rectangle nr = { ix, iy, pw - 68, 22 };
            if (CheckCollisionPointRec(mouse, nr) && IsMouseButtonPressed(MOUSE_LEFT_BUTTON))  nameActive = true;
            if (!CheckCollisionPointRec(mouse, nr) && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) nameActive = false;
            TextField(ix, iy, pw - 68, nameBuf, sizeof(nameBuf), nameActive, "Name");
            HandleTextInput(nameBuf, sizeof(nameBuf), nameActive, 31);
            strncpy(part.name, nameBuf, 31);

            float tsz = 60.0f;
            Rectangle thumbR = { ix + pw - tsz, iy - 2, tsz, tsz };
            DrawCheckerboard(thumbR.x, thumbR.y, thumbR.width, thumbR.height);
            if (a.playerSheetLoaded && part.frameW > 0 && part.frameH > 0)
            {
                int dc = part.dirCol[a.activePreviewDir], dr = part.dirRow[a.activePreviewDir];
                std::string ac = a.ActiveClipName();
                a.playerRig.ResolveFrame(selIdx, ac, dc, dr, a.activePreviewDir);
                Rectangle src = { (float)(dc * part.frameW), (float)(dr * part.frameH), (float)part.frameW, (float)part.frameH };
                DrawTexturePro(PartTex(a, selIdx), src, thumbR, { 0, 0 }, 0.0f, WHITE);
            }
            DrawRectangleLinesEx(thumbR, 1, ACCENT2);
            int dlw = MeasureText(kDirShort[a.activePreviewDir], 8);
            DrawText(kDirShort[a.activePreviewDir], (int)(thumbR.x + thumbR.width * 0.5f - dlw * 0.5f), (int)(thumbR.y + thumbR.height - 10), 8, ACCENT2);
            iy += 38;
        }

        // 4-direction frame grid
        Header("DIRECTION FRAMES", ix - 4, iy, rw - 4); iy += 26;
        for (int d = 0; d < 4; d++)
        {
            bool isActive = (d == a.activePreviewDir);
            Rectangle rowBg = { ix - 4, iy - 1, pw + 8, 38 };
            DrawRectangleRec(rowBg, isActive ? ColorAlpha(ACCENT2, 0.09f) : ColorAlpha(PANEL2, 0.0f));
            DrawRectangleLinesEx(rowBg, 1, isActive ? ColorAlpha(ACCENT2, 0.45f) : ColorAlpha(BORDER, 0.5f));

            Rectangle badge = { ix, iy + 8, 40, 18 };
            DrawRectangleRec(badge, isActive ? ColorAlpha(ACCENT2, 0.4f) : PANEL2);
            DrawRectangleLinesEx(badge, 1, isActive ? ACCENT2 : BORDER);
            int bw = MeasureText(kDirLabel[d], 9);
            DrawText(kDirLabel[d], (int)(badge.x + badge.width * 0.5f - bw * 0.5f), (int)(badge.y + 4), 9, isActive ? ACCENT2 : DIM);

            float tsz = 28.0f, thumbX = ix + pw - tsz;
            Rectangle thumbR = { thumbX, iy + 5, tsz, tsz };
            DrawCheckerboard(thumbR.x, thumbR.y, thumbR.width, thumbR.height);
            if (a.playerSheetLoaded && part.frameW > 0 && part.frameH > 0)
            {
                Rectangle src = { (float)(part.dirCol[d] * part.frameW), (float)(part.dirRow[d] * part.frameH),
                                   (float)part.frameW, (float)part.frameH };
                DrawTexturePro(PartTex(a, selIdx), src, thumbR, { 0, 0 }, 0.0f, WHITE);
            }
            DrawRectangleLinesEx(thumbR, 1, isActive ? ACCENT2 : ColorAlpha(ACCENT2, 0.3f));

            float fx = ix + 46, fw2 = thumbX - fx - 6, hf = (fw2 - 4) * 0.5f;
            DrawText("C", (int)(fx + 1),       (int)(iy + 2), 8, DIM);
            DrawText("R", (int)(fx + hf + 5),  (int)(iy + 2), 8, DIM);
            part.dirCol[d] = IntField(fx,         iy + 12, hf, part.dirCol[d], 0, 511, nullptr, mouse);
            part.dirRow[d] = IntField(fx + hf + 4, iy + 12, hf, part.dirRow[d], 0, 511, nullptr, mouse);
            iy += 42;
        }

        part.frameW  = IntField(ix,         iy, hw, part.frameW,  1, 1024, "W px", mouse);
        part.frameH  = IntField(ix + hw + 8, iy, hw, part.frameH,  1, 1024, "H px", mouse); iy += 40;
        part.offset.x = FloatField(ix,         iy, hw, part.offset.x, 1, -512, 512, "Offset X", mouse);
        part.offset.y = FloatField(ix + hw + 8, iy, hw, part.offset.y, 1, -512, 512, "Offset Y", mouse); iy += 40;
        part.z = IntField(ix, iy, hw, part.z, -100, 100, "Z order", mouse);

        Rectangle visR = { ix + hw + 8, iy, hw, 22 };
        bool vh = CheckCollisionPointRec(mouse, visR);
        DrawRectangleRec(visR, part.visible ? ColorAlpha(ACCENT2, 0.2f) : PANEL2);
        DrawRectangleLinesEx(visR, 1, part.visible ? ACCENT2 : BORDER);
        int vtw = MeasureText(part.visible ? "VIS" : "HID", 10);
        DrawText(part.visible ? "VIS" : "HID", (int)(visR.x + visR.width * 0.5f - vtw * 0.5f), (int)(visR.y + 6), 10, part.visible ? ACCENT2 : DIM);
        Label("Visible", ix + hw + 8, iy - 14);
        if (vh && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) part.visible = !part.visible;
        iy += 40;

        // Per-clip overrides
        Header("PER-CLIP OVERRIDES", ix - 4, iy, rw - 4); iy += 22;
        DrawText("Override frame per clip", (int)ix, (int)iy, 9, DIM); iy += 14;
        float clipAreaH = view.height - (iy - ry) - 6;
        Rectangle clipAreaR = { ix, iy, pw, clipAreaH };
        DrawRectangleRec(clipAreaR, { 14, 15, 20, 255 });
        DrawRectangleLinesEx(clipAreaR, 1, BORDER);
        BeginScissorMode((int)clipAreaR.x, (int)clipAreaR.y, (int)clipAreaR.width, (int)clipAreaR.height);
        float cy3 = iy + 4;
        for (int ci = 0; ci < (int)a.doc.clips.size(); ci++)
        {
            auto& clip = a.doc.clips[ci];
            auto& cm   = a.playerRig.GetOrCreateClipMap(clip.name);
            while ((int)cm.overrides.size() <= selIdx)
                { PartClipOverride ov; ov.partIndex = (int)cm.overrides.size(); cm.overrides.push_back(ov); }
            PartClipOverride& ov = cm.overrides[selIdx];

            bool isAct = (ci == a.selectedClip);
            Rectangle cRow = { ix + 2, cy3, pw - 4, 46 };
            if (isAct) DrawRectangleRec(cRow, ColorAlpha(ACCENT2, 0.07f));
            DrawRectangleLinesEx(cRow, 1, isAct ? ColorAlpha(ACCENT2, 0.3f) : ColorAlpha(BORDER, 0.5f));
            DrawText(clip.name.c_str(), (int)(ix + 6), (int)(cy3 + 2), 10, isAct ? ACCENT2 : TEXT);

            float tox = ix + pw - 18;
            Rectangle togR = { tox, cy3 + 2, 14, 14 };
            bool toh = CheckCollisionPointRec(mouse, togR);
            DrawRectangleRec(togR, ov.enabled ? ColorAlpha(ACCENT2, 0.35f) : PANEL2);
            DrawRectangleLinesEx(togR, 1, ov.enabled ? ACCENT2 : BORDER);
            if (ov.enabled) DrawText("v", (int)(togR.x + 2), (int)(togR.y + 1), 10, ACCENT2);
            if (toh && IsMouseButtonPressed(MOUSE_LEFT_BUTTON))
            {
                ov.enabled = !ov.enabled;
                if (ov.enabled) { ov.col = part.dirCol[a.activePreviewDir]; ov.row = part.dirRow[a.activePreviewDir]; }
            }

            DrawText("override", (int)(ix + 6), (int)(cy3 + 20), 9, ov.enabled ? TEXT : DIM);
            if (ov.enabled)
            {
                float mfw = (pw - 30) * 0.45f;
                ov.col = IntField(ix + 6,          cy3 + 20, mfw, ov.col, 0, 511, nullptr, mouse);
                ov.row = IntField(ix + 6 + mfw + 4, cy3 + 20, mfw, ov.row, 0, 511, nullptr, mouse);
                if (a.playerSheetLoaded && part.frameW > 0 && part.frameH > 0)
                {
                    float tsz2 = 20.0f;
                    Rectangle tr = { tox - tsz2 - 4, cy3 + 20, tsz2, tsz2 };
                    DrawCheckerboard(tr.x, tr.y, tr.width, tr.height);
                    Rectangle src = { (float)(ov.col * part.frameW), (float)(ov.row * part.frameH),
                                       (float)part.frameW, (float)part.frameH };
                    DrawTexturePro(PartTex(a, selIdx), src, tr, { 0, 0 }, 0.0f, WHITE);
                    DrawRectangleLinesEx(tr, 1, ColorAlpha(ACCENT2, 0.5f));
                }
            }
            cy3 += 52;
            if (cy3 > iy + clipAreaH - 4) break;
        }
        EndScissorMode();
    }
}

// =============================================================================
// DRAG OVERLAY
// =============================================================================

void DrawDragOverlay(AppState& a, Vector2 mouse)
{
    auto drawGhost = [&](Texture2D tex, Rectangle src, Color border){
        float sz = 56.0f;
        Rectangle dst = { mouse.x - sz * 0.5f, mouse.y - sz * 0.5f, sz, sz };
        DrawCheckerboard(dst.x, dst.y, dst.width, dst.height);
        DrawTexturePro(tex, src, dst, { 0, 0 }, 0.0f, WHITE);
        DrawRectangleLinesEx(dst, 2, border);
    };

    if (a.draggingFrame && a.dragSheetIndex >= 0 && a.dragSheetIndex < (int)a.sheets.size()
        && a.sheets[a.dragSheetIndex].loaded)
    {
        auto& sheet = a.sheets[a.dragSheetIndex];
        Rectangle src = { (float)(a.dragFrameCol * a.doc.frameW), (float)(a.dragFrameRow * a.doc.frameH),
                           (float)a.doc.frameW, (float)a.doc.frameH };
        drawGhost(sheet.tex, src, ACCENT);
        DrawText("drop into viewport / timeline", (int)(mouse.x - 28), (int)(mouse.y + 32), 9, DIM);
    }

    if (a.draggingPlayerFrame && a.playerSheetLoaded)
    {
        Texture2D ghostTex = (a.activePlayerSheet >= 0 && a.activePlayerSheet < (int)a.playerSheets.size()
                              && a.playerSheets[a.activePlayerSheet].loaded)
                             ? a.playerSheets[a.activePlayerSheet].tex : a.playerSheetTex;
        Rectangle src = { (float)(a.playerPickerCol * a.playerFrameW), (float)(a.playerPickerRow * a.playerFrameH),
                           (float)a.playerFrameW, (float)a.playerFrameH };
        drawGhost(ghostTex, src, ACCENT2);
        DrawText("drop to add part", (int)(mouse.x - 28), (int)(mouse.y + 32), 9, DIM);
    }
}

} // namespace UI
