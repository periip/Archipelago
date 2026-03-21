#include "map_window.hpp"

#include "core/player.hpp"
#include "core/sound_engine.hpp"
#include "imgui.h"
#include "systems/render_system.hpp"

void MapWindow::initialize() {
    initialize_window("Map", "The tattered map of the archipelago", GLFW_KEY_M);

    const auto& map_texture = RenderSystem::get_instance()->query_texture("ui/map");
    map_id = static_cast<ImTextureID>(static_cast<intptr_t>(map_texture.get_id()));
    // properly clamp map_size

    const float map_ratio = map_texture.get_height() / map_texture.get_width();
    map_size = ImVec2(800, map_ratio * 800);
}

void MapWindow::toggle_open() {
    /*
     * Prevent the player from toggling the map before they have it
     * This fixes the case where they press M and the map instantly opens
     * once they pick it up
     */
    if (!g_player.has_items("MAP")) {
        return;
    }

    // Play the map opening sound
    SoundEngine::get_instance()->play_sound("ui/map", 0.4);

    BaseWindow::toggle_open();
}

void MapWindow::draw_contents() {
    ImGui::Image(map_id, map_size, ImVec2(0, 1), ImVec2(1, 0));
}

ImGuiWindowFlags MapWindow::get_window_flags() const {
    return ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_AlwaysAutoResize |
           ImGuiWindowFlags_NoDecoration;
}

void MapWindow::draw() {
    if (!g_player.has_items("MAP")) {
        return;
    }

    // Size window to fit content with padding for header
    ImGui::SetNextWindowSize(ImVec2(map_size.x + 20, map_size.y + 80), ImGuiCond_Always);
    BaseWindow::draw();
}
