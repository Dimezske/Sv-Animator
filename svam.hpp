#pragma once
// =============================================================================
// svam.hpp  —  SproutVale Animation Metadata  (.svam)
//
// Binary-friendly JSON format for storing weapon/sprite animation config.
// Saved/loaded by the Sprite Animator tool.
// Read at runtime by weapon_loader.hpp to drive WeaponSheetLayout.
// =============================================================================

#include <string>
#include <vector>
#include <fstream>
#include <iostream>
#include <cstdio>
#include <nlohmann/json.hpp>

// -----------------------------------------------------------------------------
// One animation frame entry
// -----------------------------------------------------------------------------
struct SvamFrame
{
    int   sheetCol    = 0;      // column on the spritesheet (x frame index)
    int   sheetRow    = 0;      // row    on the spritesheet (y frame index, usually 0)
    float duration    = 0.1f;   // seconds this frame is held
};

// -----------------------------------------------------------------------------
// One named animation clip (e.g. "idle_right", "reload_left")
// -----------------------------------------------------------------------------
struct SvamClip
{
    std::string         name;           // e.g. "idle_right"
    std::vector<SvamFrame> frames;
    bool                loop    = true;
};

// -----------------------------------------------------------------------------
// Sound event — attached to a frame index within a clip
// -----------------------------------------------------------------------------
struct SvamSoundEvent
{
    std::string clipName;       // which clip this event belongs to
    int         frameIndex;     // which frame triggers it
    std::string soundPath;      // path to .wav / .ogg file
    float       volume = 1.0f;
};

// -----------------------------------------------------------------------------
// Full .svam document
// -----------------------------------------------------------------------------
struct SvamDocument
{
    // Spritesheet info
    std::string sheetPath;      // relative path to png
    int         frameW    = 64; // px per frame
    int         frameH    = 64;
    int         cols      = 1;  // frames per row on the sheet
    int         rows      = 1;

    // Player attachment
    float offsetX = 0.0f;      // world-px offset from playerPos per direction
    float offsetY = 0.0f;
    float offsetLeft_x  = 0.0f, offsetLeft_y  = 0.0f;
    float offsetRight_x = 0.0f, offsetRight_y = 0.0f;
    float offsetUp_x    = 0.0f, offsetUp_y    = 0.0f;
    float offsetDown_x  = 0.0f, offsetDown_y  = 0.0f;

    // Layer  (negative = under player, 0 = same, positive = over player)
    int layer = 0;

    // Animation clips
    std::vector<SvamClip>       clips;

    // Sound events
    std::vector<SvamSoundEvent> soundEvents;
};

inline nlohmann::json SvamToJson(const SvamDocument& doc)
{
    nlohmann::json j;

    j["sheet"]["path"]   = doc.sheetPath;
    j["sheet"]["frameW"] = doc.frameW;
    j["sheet"]["frameH"] = doc.frameH;
    j["sheet"]["cols"]   = doc.cols;
    j["sheet"]["rows"]   = doc.rows;

    j["attachment"]["layer"]          = doc.layer;
    j["attachment"]["offsetLeft_x"]   = doc.offsetLeft_x;
    j["attachment"]["offsetLeft_y"]   = doc.offsetLeft_y;
    j["attachment"]["offsetRight_x"]  = doc.offsetRight_x;
    j["attachment"]["offsetRight_y"]  = doc.offsetRight_y;
    j["attachment"]["offsetUp_x"]     = doc.offsetUp_x;
    j["attachment"]["offsetUp_y"]     = doc.offsetUp_y;
    j["attachment"]["offsetDown_x"]   = doc.offsetDown_x;
    j["attachment"]["offsetDown_y"]   = doc.offsetDown_y;

    j["clips"] = nlohmann::json::array();
    for (const auto& clip : doc.clips)
    {
        nlohmann::json jc;
        jc["name"] = clip.name;
        jc["loop"] = clip.loop;
        jc["frames"] = nlohmann::json::array();
        for (const auto& f : clip.frames)
        {
            nlohmann::json jf;
            jf["col"]      = f.sheetCol;
            jf["row"]      = f.sheetRow;
            jf["duration"] = f.duration;
            jc["frames"].push_back(jf);
        }
        j["clips"].push_back(jc);
    }

    j["soundEvents"] = nlohmann::json::array();
    for (const auto& se : doc.soundEvents)
    {
        nlohmann::json js;
        js["clip"]   = se.clipName;
        js["frame"]  = se.frameIndex;
        js["sound"]  = se.soundPath;
        js["volume"] = se.volume;
        j["soundEvents"].push_back(js);
    }

    return j;
}

inline bool SvamCopyFile(const std::string& from, const std::string& to)
{
    std::ifstream in(from, std::ios::binary);
    if (!in.good()) return true;

    std::ofstream out(to, std::ios::binary | std::ios::trunc);
    if (!out.is_open()) return false;

    out << in.rdbuf();
    return out.good();
}

inline bool SvamWriteJsonAtomicWithBackup(const std::string& path,
                                          const nlohmann::json& j,
                                          const char* label)
{
    if (path.empty())
    {
        std::cerr << label << " Empty save path\n";
        return false;
    }

    const std::string tmp = path + ".tmp";
    const std::string bak = path + ".bak";

    {
        std::ofstream file(tmp, std::ios::trunc);
        if (!file.is_open())
        {
            std::cerr << label << " Failed to write temp file: " << tmp << "\n";
            return false;
        }
        file << j.dump(2);
        if (!file.good())
        {
            std::cerr << label << " Failed while writing temp file: " << tmp << "\n";
            return false;
        }
    }

    if (!SvamCopyFile(path, bak))
    {
        std::cerr << label << " Failed to create backup: " << bak << "\n";
        std::remove(tmp.c_str());
        return false;
    }

    std::remove(path.c_str());
    if (std::rename(tmp.c_str(), path.c_str()) != 0)
    {
        std::cerr << label << " Failed to replace save file: " << path << "\n";
        SvamCopyFile(bak, path);
        std::remove(tmp.c_str());
        return false;
    }

    return true;
}

// =============================================================================
// SAVE
// =============================================================================
inline bool SaveSvam(const std::string& path, const SvamDocument& doc)
{
    nlohmann::json j = SvamToJson(doc);

    if (!SvamWriteJsonAtomicWithBackup(path, j, "[SVAM]"))
    {
        std::cerr << "[SVAM] Failed to save: " << path << "\n";
        return false;
    }

    std::cout << "[SVAM] Saved: " << path << "\n";
    return true;
}

// =============================================================================
// LOAD
// =============================================================================
inline bool LoadSvam(const std::string& path, SvamDocument& out)
{
    std::ifstream file(path);
    if (!file.is_open())
    {
        std::cerr << "[SVAM] Not found: " << path << "\n";
        return false;
    }

    nlohmann::json j;
    try { file >> j; }
    catch (...) { std::cerr << "[SVAM] Parse error: " << path << "\n"; return false; }

    out = SvamDocument{};

    if (j.contains("sheet"))
    {
        out.sheetPath = j["sheet"].value("path",   "");
        out.frameW    = j["sheet"].value("frameW", 64);
        out.frameH    = j["sheet"].value("frameH", 64);
        out.cols      = j["sheet"].value("cols",   1);
        out.rows      = j["sheet"].value("rows",   1);
    }

    if (j.contains("attachment"))
    {
        auto& a = j["attachment"];
        out.layer         = a.value("layer",          0);
        out.offsetLeft_x  = a.value("offsetLeft_x",   0.0f);
        out.offsetLeft_y  = a.value("offsetLeft_y",   0.0f);
        out.offsetRight_x = a.value("offsetRight_x",  0.0f);
        out.offsetRight_y = a.value("offsetRight_y",  0.0f);
        out.offsetUp_x    = a.value("offsetUp_x",     0.0f);
        out.offsetUp_y    = a.value("offsetUp_y",     0.0f);
        out.offsetDown_x  = a.value("offsetDown_x",   0.0f);
        out.offsetDown_y  = a.value("offsetDown_y",   0.0f);
    }

    if (j.contains("clips") && j["clips"].is_array())
    {
        for (auto& jc : j["clips"])
        {
            SvamClip clip;
            clip.name = jc.value("name", "");
            clip.loop = jc.value("loop", true);
            if (jc.contains("frames"))
                for (auto& jf : jc["frames"])
                    clip.frames.push_back({
                        jf.value("col",      0),
                        jf.value("row",      0),
                        jf.value("duration", 0.1f)
                    });
            out.clips.push_back(clip);
        }
    }

    if (j.contains("soundEvents") && j["soundEvents"].is_array())
    {
        for (auto& js : j["soundEvents"])
            out.soundEvents.push_back({
                js.value("clip",   ""),
                js.value("frame",  0),
                js.value("sound",  ""),
                js.value("volume", 1.0f)
            });
    }

    std::cout << "[SVAM] Loaded: " << path << "  ("
              << out.clips.size() << " clips)\n";
    return true;
}
