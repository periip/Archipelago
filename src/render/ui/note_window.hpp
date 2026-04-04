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
    std::string pending_note;  // set externally on first pickup
    int note_columns = 1;
    bool is_hovering_note = false;

    void draw_note_icon(const NoteEntry& entry, int id, bool& any_hovered);  // draws one note icon
    void draw_note_tooltip(const NoteEntry& entry);       // draws the hover preview
    void draw_note_preview(const NoteEntry& entry);
    void resize_window_to_note_preview(const NoteEntry& entry) const;
    void rebuild_entries();                               // syncs note_entries with player's collected_notes
    void update_layout();
    void draw_contents() override;
    [[nodiscard]] ImGuiWindowFlags get_window_flags() const override;
    void toggle_open() override;

public:
    void show_note(const std::string& note_name);
    [[nodiscard]] bool should_draw_when_paused() const override;

    void initialize() override;
    void reset() override;
    void draw() override;
};
