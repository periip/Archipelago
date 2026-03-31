#include "note_window.hpp"

#include <algorithm>
#include <cfloat>
#include <cmath>

#include "core/player.hpp"
#include "core/sound_engine.hpp"
#include "imgui.h"
#include "systems/render_system.hpp"

void NoteWindow::initialize() {
    initialize_window("Notes", "Your collected notes", GLFW_KEY_N);
    min_size = ImVec2(96.f, 96.f);
    default_size = ImVec2(48.f * 12.f, 0.f);
}

void NoteWindow::toggle_open() {
    /*
     * Prevent the player from toggling the note before they have it
     * This fixes the case where they press N and the note instantly opens
     * once they pick it up
     */
    if (g_player.collected_notes.empty()) {
        return;
    }

    // Play the map opening sound (same for notes)
    SoundEngine::get_instance()->play_sound("ui/map", 0.4);
    BaseWindow::toggle_open();
}

// Show the note image and description on hover (similar as crafting window's recipe)
void NoteWindow::draw_note_tooltip(const NoteEntry& entry) {
    ImGui::BeginTooltip();
    ImGui::Image(entry.preview_id, entry.preview_size, ImVec2(0, 1), ImVec2(1, 0));
    if (!entry.description.empty()) {
        ImGui::TextUnformatted(entry.description.c_str());
    }
    ImGui::EndTooltip();
}

// Draw one note icon in the note window and triggers the tooltip on hover
void NoteWindow::draw_note_icon(const NoteEntry& entry, int id) {
    ImGui::PushID(id);
    ImGui::Image(entry.icon_id, entry.icon_size, ImVec2(0, 1), ImVec2(1, 0));
    if (ImGui::IsItemHovered()) {
        draw_note_tooltip(entry);
    }
    ImGui::PopID();
}

void NoteWindow::draw_contents() {
    rebuild_entries();
    update_layout();
    if (note_entries.empty()) {
        ImGui::TextDisabled("No notes collected.");
        return;
    }

    for (int i = 0; i < static_cast<int>(note_entries.size()); i++) {
        draw_note_icon(note_entries[i], i);
        if ((i + 1) % note_columns != 0 && i + 1 < static_cast<int>(note_entries.size())) {
            ImGui::SameLine();
        }
    }
}

ImGuiWindowFlags NoteWindow::get_window_flags() const {
    return ImGuiWindowFlags_None;
}

void NoteWindow::draw() {
    if (g_player.collected_notes.empty()) {
        return;
    }

    BaseWindow::draw();
}

void NoteWindow::update_layout() {
    const ImGuiStyle& style = ImGui::GetStyle();
    const float available_width = ImGui::GetContentRegionAvail().x;
    const float icon_width = 64.f;
    const float icon_height = 64.f;
    const float child_content_width = std::max(1.0f, available_width);

    note_columns = std::max(1, static_cast<int>(std::floor((child_content_width + style.ItemSpacing.x) /
                                                           (icon_width + style.ItemSpacing.x))));
    const int rows = std::max(
        1, static_cast<int>((note_entries.size() + static_cast<std::size_t>(note_columns) - 1) / note_columns));
    const float icon_grid_height =
        static_cast<float>(rows) * icon_height + (static_cast<float>(rows) - 1) * style.ItemSpacing.y;
    const float target_height = icon_grid_height + 120.f;

    min_size = ImVec2(min_size.x, target_height);
    max_size = ImVec2(FLT_MAX, target_height);
    if (std::fabs(ImGui::GetWindowSize().y - target_height) > 0.5f) {
        ImGui::SetWindowSize(ImVec2(ImGui::GetWindowSize().x, target_height));
    }
}

// sync note_entries with g_player.collected_notes every frame
void NoteWindow::rebuild_entries() {
    note_entries.clear();

    // find the matching NoteDefinition
    for (const auto& note_name : g_player.collected_notes) {
        const NoteDefinition* def = nullptr;
        for (const auto& d : note_definitions) {
            if (d.name == note_name) {
                def = &d;
                break;
            }
        }
        if (def == nullptr) {
            continue;
        }

        NoteEntry entry;
        entry.note_name = def->name;
        entry.texture_path = def->texture;
        entry.description = def->description;
        // load the texture
        const auto& preview_texture = RenderSystem::get_instance()->query_texture(def->texture);
        entry.preview_id = static_cast<ImTextureID>(static_cast<intptr_t>(preview_texture.get_id()));
        entry.preview_size = ImVec2(preview_texture.get_width() * 20, preview_texture.get_height() * 20);
        entry.icon_id = entry.preview_id;
        entry.icon_size = ImVec2(64, 64);
        note_entries.push_back(entry);
    }
}
