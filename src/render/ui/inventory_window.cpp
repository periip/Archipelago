#include "inventory_window.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "core/ecs/registry.hpp"
#include "core/player.hpp"
#include "core/utilities.hpp"
#include "imgui.h"
#include "render/texture.hpp"
#include "render/ui/note_window.hpp"
#include "systems/render_system.hpp"

namespace {
const ImVec4 resources_header_color = ImVec4(1.0f, 1.0f, 0.0f, 1.0f);
const ImVec4 tools_header_color = ImVec4(0.5f, 0.8f, 1.0f, 1.0f);
constexpr float item_tile_size = 48.0f;
constexpr float section_vertical_padding = 4.0f;
constexpr float section_padding_total = section_vertical_padding * 2.0f;
constexpr float min_window_width = 96.0f;
constexpr float min_window_height_base = 200.0f;
constexpr float header_spacing_budget = 120.0f;
constexpr float max_tooltip_width = 260.0f;
constexpr float new_item_highlight_pulse_speed = 4.0f;
constexpr int new_item_highlight_base_alpha = 80;
constexpr int new_item_highlight_pulse_alpha = 120;
constexpr float new_item_highlight_rounding = 4.0f;

int calculate_columns(const float available_width, const float slot_width, const float spacing_x) {
    const float tile_width_with_spacing = slot_width + spacing_x;
    int columns = static_cast<int>(std::floor((available_width + spacing_x) / tile_width_with_spacing));
    if (columns < 1) {
        columns = 1;
    }
    return columns;
}

float calculate_wrapped_grid_height(const std::size_t item_count, const int columns, const float row_height,
                                    const float /*spacing_y*/) {
    if (item_count == 0) {
        return row_height;
    }
    const int rows = static_cast<int>((item_count + static_cast<std::size_t>(columns) - 1) / columns);
    return static_cast<float>(rows) * row_height;
}

void draw_new_item_highlight(const ImVec2& rect_min, const ImVec2& rect_max) {
    const float pulse = 0.5f + 0.5f * std::sin(static_cast<float>(ImGui::GetTime()) * new_item_highlight_pulse_speed);
    const ImU32 highlight_color = IM_COL32(
        255, 180, 40, static_cast<int>(new_item_highlight_base_alpha + new_item_highlight_pulse_alpha * pulse));
    ImGui::GetWindowDrawList()->AddRectFilled(rect_min, rect_max, highlight_color, new_item_highlight_rounding);
}
}  // namespace

void InventoryWindow::initialize() {
    initialize_window("Inventory", "", GLFW_KEY_Q);
    min_size = ImVec2(min_window_width, min_window_height_base);
    default_size = ImVec2(48.f * 8.f, 0.0f);
    set_hint_text("Hover your mouse to see item details. Left-click to consume food items!");
}

void InventoryWindow::draw_contents() {
    resources = get_resources();
    tools = get_tools();
    key_items = get_key_items();
    update_layout();
    draw_hint_popup();
    draw_resources();
    ImGui::Spacing();
    draw_tools();
    ImGui::Spacing();
    draw_key_items();

    if (!g_player.collected_notes.empty()) {
        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();
        if (ImGui::Button("NOTES (or press Tab)")) {
            set_open(false);
            RenderSystem::get_instance()->get_ui().get_note_window().toggle_open();
        }
    }
}

void InventoryWindow::draw_resources() {
    ImGui::TextColored(resources_header_color, "Resources");

    const ImGuiStyle& style = ImGui::GetStyle();
    const ImVec2 child_padding = ImVec2(style.WindowPadding.x, section_vertical_padding);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, child_padding);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(0.f, 0.f));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(style.ItemSpacing.x, 0.f));
    ImGui::BeginChild("ResourceList", ImVec2(0, resources_child_height), true);

    for (size_t i = 0; i < resources.size(); ++i) {
        draw_resource_row(resources[i], static_cast<int>(i));
        const bool should_wrap = ((i + 1) % static_cast<size_t>(resource_columns)) == 0;
        if (!should_wrap && i + 1 < resources.size()) {
            ImGui::SameLine();
        }
    }

    ImGui::EndChild();
    ImGui::PopStyleVar();
    ImGui::PopStyleVar();
    ImGui::PopStyleVar();
}

void InventoryWindow::draw_tools() {
    ImGui::TextColored(tools_header_color, "Tools");

    const ImGuiStyle& style = ImGui::GetStyle();
    const ImVec2 child_padding = ImVec2(style.WindowPadding.x, section_vertical_padding);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, child_padding);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(0.f, 0.f));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(style.ItemSpacing.x, 0.f));
    ImGui::BeginChild("ToolList", ImVec2(0, tools_child_height), true);

    // Get currently equipped tool
    const std::vector<ItemType>& equipped_items = g_player.equipped_items;

    for (size_t i = 0; i < tools.size(); ++i) {
        const UnstackableItem& tool = tools[i];
        const Texture& texture = Texture::get_texture_with_fallback(tool.item_texture);
        const vec4 ui_coords = texture.ui_texcoords();
        ImGui::PushID(tool.type.c_str());
        const bool is_new = seen_items.find(tool.type) == seen_items.end();

        if (is_new) {
            const ImVec2 rect_min = ImGui::GetCursorScreenPos();
            const ImVec2 rect_max = ImVec2(rect_min.x + item_tile_size, rect_min.y + item_tile_size);
            draw_new_item_highlight(rect_min, rect_max);
        }

        const bool clicked = ImGui::ImageButton("ToolButton", static_cast<ImTextureID>(texture.get_id()),
                                                ImVec2(item_tile_size, item_tile_size),
                                                ImVec2(ui_coords.x, ui_coords.y), ImVec2(ui_coords.z, ui_coords.w));
        if (clicked) {
            g_player.equip_item(tool.type);
        }

        // Draw minecraft-like grid outline if equipped
        if (std::find(equipped_items.begin(), equipped_items.end(), tool.type) != equipped_items.end()) {
            ImDrawList* draw_list = ImGui::GetWindowDrawList();
            ImVec2 button_min = ImGui::GetItemRectMin();
            ImVec2 button_max = ImGui::GetItemRectMax();
            // Inset the rect by 2 pixels to center
            button_min = ImVec2(button_min.x + 2.0f, button_min.y + 2.0f);
            button_max = ImVec2(button_max.x - 2.0f, button_max.y - 2.0f);
            const ImU32 outline_color = IM_COL32(255, 255, 255, 255);
            draw_list->AddRect(button_min, button_max, outline_color, 0.0f, 0, 3.0f);
        }

        if (ImGui::IsItemHovered()) {
            seen_items.insert(tool.type);
            ImGui::BeginTooltip();
            ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + max_tooltip_width);
            ImGui::BulletText("%.*s", static_cast<int>(tool.name.size()), tool.name.data());
            if (!tool.detail.empty()) {
                ImGui::Text("%.*s ", static_cast<int>(tool.detail.size()), tool.detail.data());
            }
            ImGui::PopTextWrapPos();
            ImGui::EndTooltip();
        }
        const bool should_wrap = ((i + 1) % static_cast<size_t>(tool_columns)) == 0;
        if (!should_wrap && i + 1 < tools.size()) {
            ImGui::SameLine();
        }

        ImGui::PopID();
    }

    ImGui::EndChild();
    ImGui::PopStyleVar();
    ImGui::PopStyleVar();
    ImGui::PopStyleVar();
}

void InventoryWindow::render_item_icon(const bool is_consumable, const Texture& texture, const vec4& ui_coords,
                                       const UnstackableItem& item) {
    const bool is_new = seen_items.find(item.type) == seen_items.end();
    const bool consumable_hint_active =
        is_consumable && Game::get_instance()->tutorial_goals.at(TutorialGoalId::CONSUMABLE).active;
    bool clicked = false;

    if (is_new && !consumable_hint_active) {
        const ImVec2 rect_min = ImGui::GetCursorScreenPos();
        const ImVec2 rect_max = ImVec2(rect_min.x + item_tile_size, rect_min.y + item_tile_size);
        draw_new_item_highlight(rect_min, rect_max);
    }

    if (is_consumable) {
        auto& consumable_hint = Game::get_instance()->tutorial_goals.at(TutorialGoalId::CONSUMABLE);
        if (consumable_hint_active) {
            auto& hint_tween = registry.tweens.get(consumable_hint.hint_entity).curr_state;
            const vec4 color = hint_tween.color;
            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(color.x, color.y, color.z, color.w));
        }
        clicked = ImGui::ImageButton(item.type.data(), static_cast<ImTextureID>(texture.get_id()), ImVec2(48, 48),
                                     ImVec2(ui_coords.x, ui_coords.y), ImVec2(ui_coords.z, ui_coords.w));
        if (consumable_hint_active) {
            ImGui::PopStyleColor();
        }
    } else {
        ImGui::Image(static_cast<ImTextureID>(texture.get_id()), ImVec2(item_tile_size, item_tile_size),
                     ImVec2(ui_coords.x, ui_coords.y), ImVec2(ui_coords.z, ui_coords.w));
    }

    if (clicked) {
        g_player.consume_item(item.type);
    }

    if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenOverlapped)) {
        seen_items.insert(item.type);
        ImGui::BeginTooltip();
        ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + max_tooltip_width);
        ImGui::Text("%.*s", static_cast<int>(item.name.size()), item.name.data());
        if (!item.detail.empty()) {
            ImGui::Text("%.*s", static_cast<int>(item.detail.size()), item.detail.data());
        }
        if (is_consumable) {
            ImGui::TextColored(ImVec4(1.0f, 0.2f, 0.2f, 1.0f), "Left click to consume");  // make it red
        }
        ImGui::PopTextWrapPos();
        ImGui::EndTooltip();
    }
}

void InventoryWindow::draw_key_items() {
    ImGui::TextColored(tools_header_color, "Key Items");

    const ImGuiStyle& style = ImGui::GetStyle();
    const ImVec2 child_padding = ImVec2(style.WindowPadding.x, section_vertical_padding);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, child_padding);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(0.f, 0.f));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(style.ItemSpacing.x, 0.f));
    ImGui::BeginChild("KeyItemsList", ImVec2(0, key_items_child_height), true);

    for (size_t i = 0; i < key_items.size(); ++i) {
        const UnstackableItem& key_item = key_items[i];
        const Texture& texture = Texture::get_texture_with_fallback(key_item.item_texture);
        const vec4 ui_coords = texture.ui_texcoords();
        ImGui::PushID(key_item.type.c_str());

        const bool is_consumable = item_definitions.at(key_item.type).is_consumable;

        render_item_icon(is_consumable, texture, ui_coords, key_item);

        const bool should_wrap = ((i + 1) % static_cast<size_t>(key_item_columns)) == 0;
        if (!should_wrap && i + 1 < key_items.size()) {
            ImGui::SameLine();
        }

        ImGui::PopID();
    }

    ImGui::EndChild();
    ImGui::PopStyleVar();
    ImGui::PopStyleVar();
    ImGui::PopStyleVar();
}

void InventoryWindow::draw_resource_row(const StackableItem& item, int id) {
    ImGui::PushID(id);

    const Texture& texture = Texture::get_texture_with_fallback(item.item_texture);
    const vec4 ui_coords = texture.ui_texcoords();

    const bool is_consumable = item_definitions.at(item.type).is_consumable;

    render_item_icon(is_consumable, texture, ui_coords, static_cast<UnstackableItem>(item));

    char count_text[32];
    std::snprintf(count_text, sizeof(count_text), "x%d", item.count);

    const ImVec2 item_max = ImGui::GetItemRectMax();
    const ImVec2 text_size = ImGui::CalcTextSize(count_text);
    const ImVec2 text_pos = ImVec2(item_max.x - text_size.x - 2.f, item_max.y - text_size.y - 1.f);
    const ImVec2 bg_min = ImVec2(text_pos.x - 2.f, text_pos.y - 1.f);
    const ImVec2 bg_max = ImVec2(text_pos.x + text_size.x + 2.f, text_pos.y + text_size.y + 1.f);

    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    draw_list->AddRectFilled(bg_min, bg_max, IM_COL32(0, 0, 0, 64), 2.f);
    draw_list->AddText(text_pos, IM_COL32(255, 255, 255, 255), count_text);
    ImGui::PopID();
}

std::vector<InventoryWindow::StackableItem> InventoryWindow::get_resources() {
    const auto& items = g_player.inventory().items;
    std::vector<StackableItem> out;
    out.reserve(items.size());

    for (const auto& [item_type, amount] : items) {
        const ItemDefinition& item_definition = item_definitions[item_type];
        if (item_definition.is_equipable || item_definition.is_important) {
            continue;
        }

        out.emplace_back(item_type, item_definition.clean_name, amount, item_definition.tooltip,
                         "items/" + to_snake_case(std::string(item_definition.clean_name)));
    }

    return out;
}

std::vector<InventoryWindow::UnstackableItem> InventoryWindow::get_tools() {
    const auto& items = g_player.inventory().items;
    std::vector<UnstackableItem> out;
    out.reserve(items.size());

    for (const auto& [item_type, amount] : items) {
        const ItemDefinition& item_definition = item_definitions[item_type];
        if (!item_definition.is_equipable || item_definition.is_important) {
            continue;
        }

        out.emplace_back(item_type, item_definition.clean_name, item_definition.tooltip,
                         "items/" + to_snake_case(std::string(item_definition.clean_name)));
    }

    return out;
}

std::vector<InventoryWindow::UnstackableItem> InventoryWindow::get_key_items() {
    const auto& items = g_player.inventory().items;
    std::vector<UnstackableItem> out;
    out.reserve(items.size());

    for (const auto& [item_type, amount] : items) {
        const ItemDefinition& item_definition = item_definitions[item_type];
        if (!item_definition.is_important) {
            continue;
        }

        out.emplace_back(item_type, item_definition.clean_name, item_definition.tooltip,
                         "items/" + to_snake_case(std::string(item_definition.clean_name)));
    }

    return out;
}

void InventoryWindow::update_layout() {
    const float available_width = ImGui::GetContentRegionAvail().x;
    if (available_width <= 0.0f) {
        return;
    }

    const ImGuiStyle& style = ImGui::GetStyle();
    const float child_content_width = std::max(1.0f, available_width - style.WindowPadding.x * 2.0f);
    const float resource_slot_width = item_tile_size;
    const float resource_row_height = item_tile_size;
    const float tool_slot_width = item_tile_size;
    const float tool_row_height = item_tile_size;
    const float keys_slot_width = item_tile_size;
    const float keys_row_height = item_tile_size;

    resource_columns = calculate_columns(child_content_width, resource_slot_width, style.ItemSpacing.x);
    tool_columns = calculate_columns(child_content_width, tool_slot_width, style.ItemSpacing.x);
    key_item_columns = calculate_columns(child_content_width, keys_slot_width, style.ItemSpacing.x);
    resources_child_height =
        calculate_wrapped_grid_height(resources.size(), resource_columns, resource_row_height, style.ItemSpacing.y) +
        section_padding_total;
    tools_child_height =
        calculate_wrapped_grid_height(tools.size(), tool_columns, tool_row_height, style.ItemSpacing.y) +
        section_padding_total;
    key_items_child_height =
        calculate_wrapped_grid_height(key_items.size(), key_item_columns, keys_row_height, style.ItemSpacing.y) +
        section_padding_total;

    const float content_height = resources_child_height + tools_child_height + key_items_child_height +
                                 style.ItemSpacing.y * 8.f + header_spacing_budget;
    float target_height = content_height;
    const float hint_height = get_hint_popup_height(available_width);
    if (hint_height > 0.f) {
        target_height += hint_height + style.ItemSpacing.y;  // draw_hint_popup ends with ImGui::Spacing()
    }
    apply_dynamic_height(target_height, min_window_height_base, true);
}
