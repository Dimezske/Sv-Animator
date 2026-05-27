#pragma once
// player_io.hpp — save/load player rig as a JSON sidecar (<base>.player.json)
#include "app_state.hpp"
#include "nlohmann/json.hpp"
#include <fstream>
#include <string>

static inline std::string PlayerJsonPath(const std::string& svamPath)
{
    size_t dot = svamPath.rfind('.');
    return (dot != std::string::npos ? svamPath.substr(0, dot) : svamPath) + ".player.json";
}

inline nlohmann::json PlayerRigToJson(const AppState& a)
{
    using json = nlohmann::json;
    json root;

    // Sheet paths
    json sheetArr = json::array();
    for (const auto& s : a.playerSheets)
        if (s.loaded) sheetArr.push_back(s.path);
    root["playerSheets"]      = sheetArr;
    root["activePlayerSheet"] = a.activePlayerSheet;
    root["playerFrameW"]      = a.playerFrameW;
    root["playerFrameH"]      = a.playerFrameH;

    // Parts
    json partsArr = json::array();
    for (int i = 0; i < (int)a.playerRig.parts.size(); i++)
    {
        const auto& p = a.playerRig.parts[i];
        json jp;
        jp["name"]    = p.name;
        jp["frameW"]  = p.frameW;
        jp["frameH"]  = p.frameH;
        jp["offsetX"] = p.offset.x;
        jp["offsetY"] = p.offset.y;
        jp["z"]       = p.z;
        jp["visible"] = p.visible;
        auto it = a.partSheetIndex.find(i);
        jp["sheetIdx"] = (it != a.partSheetIndex.end()) ? it->second : 0;
        json dirs = json::array();
        for (int d = 0; d < 4; d++)
            dirs.push_back({ {"col", p.dirCol[d]}, {"row", p.dirRow[d]} });
        jp["dirs"] = dirs;
        partsArr.push_back(jp);
    }
    root["parts"] = partsArr;

    // Clip overrides
    json clipMapsArr = json::array();
    for (const auto& cm : a.playerRig.clipMaps)
    {
        json jcm;
        jcm["clipName"] = cm.clipName;
        json ovs = json::array();
        for (const auto& ov : cm.overrides)
            ovs.push_back({ {"partIdx", ov.partIndex}, {"col", ov.col},
                            {"row", ov.row}, {"enabled", ov.enabled} });
        jcm["overrides"] = ovs;
        clipMapsArr.push_back(jcm);
    }
    root["clipMaps"] = clipMapsArr;

    return root;
}

inline bool SavePlayerRig(const std::string& svamPath, const AppState& a)
{
    nlohmann::json root = PlayerRigToJson(a);

    return SvamWriteJsonAtomicWithBackup(PlayerJsonPath(svamPath), root, "[PLAYER]");
}

inline bool LoadPlayerRig(const std::string& svamPath, AppState& a)
{
    using json = nlohmann::json;
    std::ifstream f(PlayerJsonPath(svamPath));
    if (!f.is_open()) return false;
    json root;
    try { root = json::parse(f); } catch (...) { return false; }

    for (auto& s : a.playerSheets) if (s.loaded) UnloadTexture(s.tex);
    a.playerSheets.clear();

    if (root.contains("playerSheets"))
    {
        for (const auto& sp : root["playerSheets"])
        {
            std::string p = sp.get<std::string>();
            SheetEntry e{};
            snprintf(e.path, sizeof(e.path), "%s", p.c_str());
            e.tex    = LoadTexture(p.c_str());
            e.loaded = (e.tex.id > 0);
            if (e.loaded) a.playerSheets.push_back(e);
        }
    }
    if (root.contains("activePlayerSheet")) a.activePlayerSheet = root["activePlayerSheet"].get<int>();
    if (root.contains("playerFrameW"))      a.playerFrameW      = root["playerFrameW"].get<int>();
    if (root.contains("playerFrameH"))      a.playerFrameH      = root["playerFrameH"].get<int>();
    a.SyncActivePlayerSheet();

    a.playerRig.parts.clear();
    a.playerRig.clipMaps.clear();
    a.partSheetIndex.clear();

    if (root.contains("parts"))
    {
        for (int i = 0; i < (int)root["parts"].size(); i++)
        {
            const auto& jp = root["parts"][i];
            PlayerBodyPart p;
            if (jp.contains("name"))     snprintf(p.name, sizeof(p.name), "%s", jp["name"].get<std::string>().c_str());
            if (jp.contains("frameW"))   p.frameW   = jp["frameW"].get<int>();
            if (jp.contains("frameH"))   p.frameH   = jp["frameH"].get<int>();
            if (jp.contains("offsetX"))  p.offset.x = jp["offsetX"].get<float>();
            if (jp.contains("offsetY"))  p.offset.y = jp["offsetY"].get<float>();
            if (jp.contains("z"))        p.z        = jp["z"].get<int>();
            if (jp.contains("visible"))  p.visible  = jp["visible"].get<bool>();
            if (jp.contains("sheetIdx")) a.partSheetIndex[i] = jp["sheetIdx"].get<int>();
            if (jp.contains("dirs"))
                for (int d = 0; d < 4 && d < (int)jp["dirs"].size(); d++)
                {
                    p.dirCol[d] = jp["dirs"][d]["col"].get<int>();
                    p.dirRow[d] = jp["dirs"][d]["row"].get<int>();
                }
            a.playerRig.parts.push_back(p);
        }
    }

    if (root.contains("clipMaps"))
    {
        for (const auto& jcm : root["clipMaps"])
        {
            ClipPartMap cm;
            if (jcm.contains("clipName")) cm.clipName = jcm["clipName"].get<std::string>();
            if (jcm.contains("overrides"))
                for (const auto& jov : jcm["overrides"])
                {
                    PartClipOverride ov;
                    if (jov.contains("partIdx")) ov.partIndex = jov["partIdx"].get<int>();
                    if (jov.contains("col"))     ov.col       = jov["col"].get<int>();
                    if (jov.contains("row"))     ov.row       = jov["row"].get<int>();
                    if (jov.contains("enabled")) ov.enabled   = jov["enabled"].get<bool>();
                    cm.overrides.push_back(ov);
                }
            a.playerRig.clipMaps.push_back(cm);
        }
    }
    return true;
}
