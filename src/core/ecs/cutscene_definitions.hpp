#pragma once

#include <string>
#include <unordered_map>
#include <vector>

struct CutscenePanelDefinition {
    std::string image_id;            // texture key e.g. "cutscene/panel_01"
    std::string subtitle;            // optional, empty = no subtitle
    std::string music_id;            // optional, empty = keep current music
    float music_volume = 1.f;        // normalized 0-1 volume for this panel's music
    bool music_loop = true;          // true = loop forever, false = play once
    float duration_ms = 3000.f;      // how long this panel displays
    bool fade_transition = true;     // true = fade in/out, false = instant cut
    float fade_duration_ms = 500.f;  // only relevant if fade_transition = true
};

struct CutsceneDefinition {
    std::string name;
    bool finished = false;                 // true once the cutscene has been completed or skipped
    std::string on_complete_music_id;      // music to play after cutscene ends
    float on_complete_music_volume = 1.f;  // normalized 0-1
    std::vector<CutscenePanelDefinition> panels;
};

extern std::unordered_map<std::string, CutsceneDefinition> cutscene_definitions;

void load_cutscene_definitions(const std::string& path);
