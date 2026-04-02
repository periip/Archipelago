#pragma once

#include <imgui.h>
#include <set>
#include <string>
#include <vector>

#include "base_window.hpp"
#include "core/ecs/item_definitions.hpp"

class NoteWindow final : public BaseWindow {
    struct NoteEntry {
        std::string note_name;       // matches with notes.json
        std::string texture_path;    // e.g. "note/music_puzzle_note"
        std::string description;     // flavour text
        ImTextureID icon_id = 0;     // texture ID for the small icon
        ImVec2 icon_size;            // fixed small size (64x64)
        ImTextureID preview_id = 0;  // texture ID for the large tooltip preview
        ImVec2 preview_size;         // full scaled size for the tooltip
    };

    std::vector<NoteEntry> note_entries;
    std::set<std::string> seen_notes;
    int note_columns = 1;

    void draw_note_icon(const NoteEntry& entry, int id);  // draws one note icon
    void draw_note_tooltip(const NoteEntry& entry);       // draws the hover preview
    void rebuild_entries();                               // syncs note_entries with player's collected_notes
    void update_layout();
    void draw_contents() override;
    [[nodiscard]] ImGuiWindowFlags get_window_flags() const override;
    void toggle_open() override;

public:
    void initialize() override;
    void reset() override;
    void draw() override;
    void reset() override;
};
