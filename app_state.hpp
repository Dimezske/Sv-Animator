#pragma once
#include "raylib.h"
#include "svam.hpp"

#include <vector>
#include <string>
#include <cstring>
#include <algorithm>
#include <unordered_map>

// =============================================================================
// DIRECTION
// =============================================================================
enum Direction { DIR_DOWN = 0, DIR_LEFT = 1, DIR_RIGHT = 2, DIR_UP = 3 };

inline constexpr const char* kDirLabel[4] = { "Down", "Left", "Right", "Up" };
inline constexpr const char* kDirShort[4] = { "D",    "L",    "R",     "U" };

// =============================================================================
// PLAYER RIG
// =============================================================================

struct PlayerBodyPart
{
    char    name[32]   = "part";
    int     dirCol[4]  = { 0, 0, 0, 0 };   // per-direction default column
    int     dirRow[4]  = { 0, 0, 0, 0 };   // per-direction default row
    int     frameW     = 64;
    int     frameH     = 64;
    Vector2 offset     = { 0, 0 };
    int     z          = 0;
    bool    visible    = true;
    bool    dragging   = false;
    Vector2 dragOffset = { 0, 0 };
};

struct PartClipOverride
{
    int  partIndex = 0;
    int  col       = 0;
    int  row       = 0;
    bool enabled   = false;
};

struct ClipPartMap
{
    std::string                  clipName;
    std::vector<PartClipOverride> overrides;
};

struct PlayerRig
{
    std::vector<PlayerBodyPart> parts;
    std::vector<ClipPartMap>    clipMaps;
    int selectedPart = -1;

    ClipPartMap& GetOrCreateClipMap(const std::string& name)
    {
        for (auto& cm : clipMaps)
            if (cm.clipName == name) return cm;

        ClipPartMap cm;
        cm.clipName = name;
        cm.overrides.resize(parts.size());
        for (int i = 0; i < (int)parts.size(); i++)
            cm.overrides[i].partIndex = i;

        clipMaps.push_back(cm);
        return clipMaps.back();
    }

    void AddPart(const PlayerBodyPart& p)
    {
        parts.push_back(p);
        int idx = (int)parts.size() - 1;
        for (auto& cm : clipMaps)
        {
            PartClipOverride ov;
            ov.partIndex = idx;
            ov.col = p.dirCol[DIR_DOWN];
            ov.row = p.dirRow[DIR_DOWN];
            cm.overrides.push_back(ov);
        }
    }

    void RemovePart(int idx)
    {
        if (idx < 0 || idx >= (int)parts.size()) return;
        parts.erase(parts.begin() + idx);
        for (auto& cm : clipMaps)
            if (idx < (int)cm.overrides.size())
                cm.overrides.erase(cm.overrides.begin() + idx);
        if (selectedPart >= (int)parts.size())
            selectedPart = (int)parts.size() - 1;
    }

    // Resolve final col/row for a part given clip name and direction.
    // Per-clip overrides layer on top of the directional base.
    void ResolveFrame(int partIdx, const std::string& clipName,
                      int& outCol, int& outRow, int dir = DIR_DOWN) const
    {
        if (partIdx < 0 || partIdx >= (int)parts.size())
            { outCol = outRow = 0; return; }

        const PlayerBodyPart& p = parts[partIdx];
        int d = (dir >= 0 && dir < 4) ? dir : DIR_DOWN;
        outCol = p.dirCol[d];
        outRow = p.dirRow[d];

        for (const auto& cm : clipMaps)
        {
            if (cm.clipName != clipName) continue;
            if (partIdx < (int)cm.overrides.size() && cm.overrides[partIdx].enabled)
            {
                outCol = cm.overrides[partIdx].col;
                outRow = cm.overrides[partIdx].row;
            }
            return;
        }
    }
};

// =============================================================================
// MISC HELPERS
// =============================================================================

struct Tabs { enum Value { SPRITESHEET, PLAYER } active = SPRITESHEET; };

struct ScrollArea
{
    float offsetY = 0.0f;
    float maxY    = 0.0f;

    void Update(float wheel, float contentH, float viewH)
    {
        maxY    = std::max(0.0f, contentH - viewH);
        offsetY = std::clamp(offsetY - wheel * 18.0f, 0.0f, maxY);
    }
};

struct SheetEntry
{
    char      path[256] = "";
    Texture2D tex       = { 0 };
    bool      loaded    = false;
};

struct SceneEntity
{
    enum Type { SPRITE, PLAYER } type = SPRITE;
    int     sheetIndex         = 0;
    int     col = 0, row = 0;
    Vector2 pos                = { 0, 0 };
    Vector2 scale              = { 1, 1 };
    float   rotation           = 0.0f;
    int     z                  = 0;
    bool    visible            = true;
    bool    dragging           = false;
    Vector2 dragOffset         = { 0, 0 };
    bool    animated           = false;
    int     clipIndex          = -1;
    int     frameIndex         = 0;
    float   timer              = 0.0f;
    bool    universalPlayer    = false;
    int     frameW = 64, frameH = 64;
};

// =============================================================================
// APP STATE
// =============================================================================

struct AppState
{
    SvamDocument doc;

    // ── Sprite sheets ────────────────────────────────────────────────────────
    std::vector<SheetEntry> sheets;
    int  activeSheet          = 0;
    bool sheetLoaded          = false;
    Texture2D sheetTex        = { 0 };
    char sheetPathBuf[256]    = "assets/trm17.png";
    char newSheetPathBuf[256] = "assets/trm17.png";
    bool sheetPathActive      = false;

    // ── Player sheets ────────────────────────────────────────────────────────
    std::vector<SheetEntry> playerSheets;
    int  activePlayerSheet          = 0;
    bool playerSheetLoaded          = false;
    Texture2D playerSheetTex        = { 0 };
    char playerSheetPathBuf[256]    = "assets/xplayer.png";
    char newPlayerSheetPathBuf[256] = "assets/xplayer.png";
    bool playerSheetPathActive      = false;
    int  playerFrameW = 64, playerFrameH = 64;

    // ── Frame picker ─────────────────────────────────────────────────────────
    int pickerCol = 0, pickerRow = 0;
    int playerPickerCol = 0, playerPickerRow = 0;

    // ── Drag ─────────────────────────────────────────────────────────────────
    bool    draggingFrame       = false;
    int     dragSheetIndex      = 0;
    int     dragFrameCol        = 0, dragFrameRow = 0;
    Vector2 dragPos             = { 0, 0 };
    bool    draggingPlayerFrame = false;
    Vector2 playerDragPos       = { 0, 0 };

    // ── Scene ────────────────────────────────────────────────────────────────
    std::vector<SceneEntity> sceneEntities;
    int selectedSceneEntity = -1;
    int playerEntityIndex   = -1;

    // ── Player rig ───────────────────────────────────────────────────────────
    PlayerRig playerRig;
    std::unordered_map<int, int> partSheetIndex;   // part index → sheet index

    // ── Canvas ───────────────────────────────────────────────────────────────
    Vector2 canvasOffset       = { 0, 0 };
    float   canvasZoom         = 3.0f;
    Vector2 playerCanvasOffset = { 0, 0 };
    float   playerCanvasZoom   = 2.0f;
    bool    showGuides         = true;
    bool    showGrid           = true;

    // ── Scrolling ────────────────────────────────────────────────────────────
    ScrollArea sheetPreviewScroll;
    ScrollArea clipScroll;
    ScrollArea partListScroll;
    ScrollArea playerSheetPreviewScroll;

    // ── Sprite animation preview ──────────────────────────────────────────────
    int   selectedClip        = 0;
    int   selectedFrameInClip = -1;
    int   previewFrame        = 0;
    float previewTimer        = 0.0f;
    bool  previewPlaying      = false;

    // ── Player animation preview ──────────────────────────────────────────────
    int   playerPreviewFrame   = 0;
    float playerPreviewTimer   = 0.0f;
    bool  playerPreviewPlaying = false;
    int   activePreviewDir     = DIR_DOWN;
    bool  playerDirPinned      = false;

    // ── Clip editing ─────────────────────────────────────────────────────────
    char clipNameBuf[64]  = "idle_right";
    bool clipNameActive   = false;

    // ── Sound editing ────────────────────────────────────────────────────────
    char soundPathBuf[256] = "";
    bool soundPathActive   = false;

    // ── File I/O ─────────────────────────────────────────────────────────────
    char loadPath[256]     = "assets/sprite.svam";
    bool loadPathActive    = false;
    bool saveModalOpen     = false;
    char saveModalBuf[256] = "assets/sprite.svam";
    bool saveModalActive   = true;

    bool        dirty             = false;
    bool        safetyInitialized = false;
    bool        loadConfirmOpen   = false;
    bool        exitConfirmOpen   = false;
    bool        quitRequested     = false;
    bool        autosaveEnabled   = true;
    float       autosaveTimer     = 0.0f;
    float       autosaveInterval  = 30.0f;
    std::string lastSavedPath;
    std::string lastCleanSignature;
    std::string lastObservedSignature;

    // ── UI ───────────────────────────────────────────────────────────────────
    Tabs tabs;
    std::string statusMsg   = "Ready.";
    float       statusTimer = 0.0f;

    // ── Methods ──────────────────────────────────────────────────────────────

    void SetStatus(const std::string& msg)
    {
        statusMsg   = msg;
        statusTimer = 3.0f;
    }

    std::string ActiveClipName() const
    {
        if (selectedClip >= 0 && selectedClip < (int)doc.clips.size())
            return doc.clips[selectedClip].name;
        return "";
    }

    void SyncActiveSheet()
    {
        if (sheets.empty()) { sheetLoaded = false; sheetTex = Texture2D{0}; return; }
        activeSheet = std::clamp(activeSheet, 0, (int)sheets.size() - 1);
        sheetLoaded = sheets[activeSheet].loaded;
        sheetTex    = sheets[activeSheet].tex;
        strncpy(sheetPathBuf, sheets[activeSheet].path, 255);
    }

    void SyncActivePlayerSheet()
    {
        if (playerSheets.empty())
        {
            playerSheetLoaded = false;
            playerSheetTex    = Texture2D{0};
            playerSheetPathBuf[0] = '\0';
            return;
        }
        activePlayerSheet = std::clamp(activePlayerSheet, 0, (int)playerSheets.size() - 1);
        playerSheetLoaded = playerSheets[activePlayerSheet].loaded;
        playerSheetTex    = playerSheets[activePlayerSheet].tex;
        strncpy(playerSheetPathBuf, playerSheets[activePlayerSheet].path, 255);
    }

    void EnsureUniversalPlayer()
    {
        if (playerEntityIndex >= 0 && playerEntityIndex < (int)sceneEntities.size()) return;
        SceneEntity p;
        p.type            = SceneEntity::PLAYER;
        p.universalPlayer = true;
        p.pos             = { 0, 0 };
        sceneEntities.push_back(p);
        playerEntityIndex = (int)sceneEntities.size() - 1;
    }
};
