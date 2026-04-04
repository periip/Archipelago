#include "note_window.hpp"

#include <algorithm>
#include <cmath>

#include "core/player.hpp"
#include "core/sound_engine.hpp"
#include "imgui.h"
#include "systems/render_system.hpp"

namespace {
constexpr float new_item_highlight_pulse_speed = 4.0f;
constexpr int new_item_highlight_base_alpha = 80;
constexpr int new_item_highlight_pulse_alpha = 120;
constexpr float new_item_highlight_rounding = 4.0f;

void draw_new_item_highlight(const ImVec2& rect_min, const ImVec2& rect_max) {
    const float pulse = 0.5f + 0.5f * std::sin(static_cast<float>(ImGui::GetTime()) * new_item_highlight_pulse_speed);
    const ImU32 highlight_color = IM_COL32(
        255, 180, 40, static_cast<int>(new_item_highlight_base_alpha + new_item_highlight_pulse_alpha * pulse));
    ImGui::GetWindowDrawList()->AddRectFilled(rect_min, rect_max, highlight_color, new_item_highlight_rounding);
}
}  // namespace

void NoteWindow::initialize() {
    initialize_window("Notes", "Your collected notes", GLFW_KEY_TAB);
    min_size = ImVec2(96.f, 96.f);
    default_size = ImVec2(48.f * 12.f, 0.f);
    set_hint_text("Hover your mouse over a note to read its content.");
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

    // Clear pending note when closing
    if (!is_open()) {
        pending_note.clear();
    }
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

void NoteWindow::resize_window_to_note_preview(const NoteEntry& entry) const {
    const ImGuiStyle& style = ImGui::GetStyle();
    float required_content_width = entry.preview_size.x;
    float required_content_height = entry.preview_size.y;

    if (!entry.description.empty()) {
        const ImVec2 text_size = ImGui::CalcTextSize(entry.description.c_str());
        required_content_width = std::max(required_content_width, text_size.x);
        required_content_height += text_size.y;
    }

    const float dismiss_button_width =
        ImGui::CalcTextSize("Dismiss").x + style.FramePadding.x * 2.0f + style.ItemInnerSpacing.x * 2.0f;
    required_content_width = std::max(required_content_width, dismiss_button_width);
    required_content_height += style.ItemSpacing.y;  // ImGui::Spacing()
    required_content_height += ImGui::GetFrameHeight();

    const ImVec2 available_content = ImGui::GetContentRegionAvail();
    const ImVec2 current_window_size = ImGui::GetWindowSize();
    const ImVec2 target_window_size = ImVec2(current_window_size.x + (required_content_width - available_content.x),
                                             current_window_size.y + (required_content_height - available_content.y));

    if (std::fabs(current_window_size.x - target_window_size.x) > 0.5f ||
        std::fabs(current_window_size.y - target_window_size.y) > 0.5f) {
        ImGui::SetWindowSize(target_window_size);
    }
}

// Draw one note icon in the note window and triggers the tooltip on hover
void NoteWindow::draw_note_icon(const NoteEntry& entry, int id, bool& any_hovered) {
    const bool is_new = seen_notes.find(entry.note_name) == seen_notes.end();

    ImGui::PushID(id);
    ImGui::BeginGroup();
    if (is_new) {
        const ImVec2 rect_min = ImGui::GetCursorScreenPos();
        const ImVec2 rect_max = ImVec2(rect_min.x + entry.icon_size.x, rect_min.y + entry.icon_size.y);
        draw_new_item_highlight(rect_min, rect_max);
    }
    ImGui::Image(entry.icon_id, entry.icon_size, ImVec2(0, 1), ImVec2(1, 0));
    if (ImGui::IsItemHovered()) {
        seen_notes.insert(entry.note_name);
        draw_note_tooltip(entry);
        any_hovered = true;
    }
    ImGui::EndGroup();
    ImGui::PopID();
}

void NoteWindow::draw_note_preview(const NoteEntry& entry) {
    ImGui::Image(entry.preview_id, entry.preview_size, ImVec2(0, 1), ImVec2(1, 0));
    if (!entry.description.empty()) {
        ImGui::TextUnformatted(entry.description.c_str());
    }
    ImGui::Spacing();
    if (ImGui::Button("Dismiss") || ImGui::IsKeyPressed(ImGuiKey_Tab)) {
        pending_note.clear();
        set_open(false);
        // unpauses
        Game::get_instance()->state = Game::State::PLAYING;
    }
}

bool NoteWindow::should_draw_when_paused() const {
    return !pending_note.empty() || is_hovering_note;
}

void NoteWindow::draw_contents() {
    rebuild_entries();

    // Auto-show a newly picked up note
    if (!pending_note.empty()) {
        for (const auto& entry : note_entries) {
            if (entry.note_name == pending_note) {
                resize_window_to_note_preview(entry);
                draw_note_preview(entry);
                return;  // skip the grid while previewing
            }
        }
        // Note wasn't found in entries, clear it
        pending_note.clear();
    }

    update_layout();
    draw_hint_popup();

    if (note_entries.empty()) {
        ImGui::TextDisabled("No notes collected.");
        return;
    }

    bool any_hovered = false;  // keeping track
    for (int i = 0; i < static_cast<int>(note_entries.size()); i++) {
        draw_note_icon(note_entries[i], i, any_hovered);
        if ((i + 1) % note_columns != 0 && i + 1 < static_cast<int>(note_entries.size())) {
            ImGui::SameLine();
        }
    }
    if (any_hovered && !is_hovering_note) {
        Game::get_instance()->state = Game::State::PAUSED;
    } else if (!any_hovered && is_hovering_note) {
        Game::get_instance()->state = Game::State::PLAYING;
    }
    is_hovering_note = any_hovered;
}

ImGuiWindowFlags NoteWindow::get_window_flags() const {
    return ImGuiWindowFlags_None;
}

void NoteWindow::draw() {
    if (g_player.collected_notes.empty()) {
        pending_note.clear();
        return;
    }

    if (!is_open()) {
        if (!pending_note.empty()) {
            pending_note.clear();
            // unpause
            Game::get_instance()->state = Game::State::PLAYING;
        }
        if (is_hovering_note) {
            is_hovering_note = false;
            Game::get_instance()->state = Game::State::PLAYING;
        }
    }

    BaseWindow::draw();
}

void NoteWindow::update_layout() {
    const float available_width = ImGui::GetContentRegionAvail().x;
    const ImGuiStyle& style = ImGui::GetStyle();
    float height_padding = 120.f;
    const float hint_height = get_hint_popup_height(available_width);
    if (hint_height > 0.f) {
        height_padding += hint_height + style.ItemSpacing.y;  // draw_hint_popup ends with ImGui::Spacing()
    }
    apply_wrapped_grid_height(note_entries.size(), available_width, 64.f, 64.f, height_padding, note_columns, 0.f,
                              false);
}

void NoteWindow::show_note(const std::string& note_name) {
    pending_note = note_name;
    set_open(true);
    // game should be paused when the note is opened
    Game::get_instance()->state = Game::State::PAUSED;
}

void NoteWindow::reset() {
    BaseWindow::reset();  // resets the hint
    seen_notes.clear();
    pending_note.clear();
    is_hovering_note = false;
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
