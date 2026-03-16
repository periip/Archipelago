#include "note_window.hpp"

#include <iostream>

#include "core/player.hpp"
#include "core/sound_engine.hpp"
#include "imgui.h"
#include "systems/render_system.hpp"

void NoteWindow::initialize() {
    initialize_window("Note", "A parchment paper note for the player right after they completed the music puzzle",
                      GLFW_KEY_N);

    const auto& note_texture = RenderSystem::get_instance()->query_texture("note/puzzle_note");
    note_id = static_cast<ImTextureID>(static_cast<intptr_t>(note_texture.get_id()));
    note_size = ImVec2(note_texture.get_width() * 30, note_texture.get_height() * 30);
}

void NoteWindow::toggle_open() {
    /*
     * Prevent the player from toggling the note before they have it
     * This fixes the case where they press N and the note instantly opens
     * once they pick it up
     */
    if (!g_player.has_items(ItemType::MUSIC_PUZZLE_NOTE)) {
        return;
    }

    // Play the map opening sound (same for notes)
    SoundEngine::get_instance()->play_sound("ui/map", 0.4);

    BaseWindow::toggle_open();
}

void NoteWindow::draw_contents() {
    ImGui::Image(note_id, note_size, ImVec2(0, 1), ImVec2(1, 0));
}

ImGuiWindowFlags NoteWindow::get_window_flags() const {
    return ImGuiWindowFlags_NoScrollbar;
}

void NoteWindow::draw() {
    if (!g_player.has_items(ItemType::MUSIC_PUZZLE_NOTE)) {
        return;
    }

    // Size window to fit content with padding for header
    ImGui::SetNextWindowSize(ImVec2(note_size.x + 20, note_size.y + 80), ImGuiCond_Once);
    BaseWindow::draw();
}
