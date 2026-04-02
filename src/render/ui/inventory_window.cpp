#include "inventory_window.hpp"

#include <cstdio>

#include "core/player.hpp"
#include "imgui.h"
#include "render/texture.hpp"
#include "systems/render_system.hpp"

namespace {
const ImVec4 resources_header_color = ImVec4(1.0f, 1.0f, 0.0f, 1.0f);
const ImVec4 tools_header_color = ImVec4(0.5f, 0.8f, 1.0f, 1.0f);
}  // namespace

void InventoryWindow::initialize() {
    initialize_window("Inventory", "This is the Inventory window!", GLFW_KEY_Q);
    min_size = ImVec2(96.f, 96.f);
    default_size = ImVec2(48.f * 8.f, 0.0f);
}

void InventoryWindow::draw_contents() {
    resources = get_resources();
    tools = get_tools();
    draw_resources();
    ImGui::Spacing();
    draw_tools();
}

void InventoryWindow::draw_resources() {
    ImGui::TextColored(resources_header_color, "Resources");

    ImGui::BeginChild("ResourceList", ImVec2(0, 200),
                      true);  // if content exceeds 200px, scroller shows up

    for (size_t i = 0; i < resources.size(); ++i) {
        draw_resource_row(resources[i], static_cast<int>(i));
    }

    ImGui::EndChild();
}

void InventoryWindow::draw_tools() {
    ImGui::TextColored(tools_header_color, "Tools");

    ImGui::BeginChild("ToolList", ImVec2(0, 100), true);

    // Get currently equipped tool
    const std::vector<ItemType>& equipped_items = g_player.equipped_items;

    for (const ToolItem& tool : tools) {
        const Texture& texture = Texture::get_texture_with_fallback(tool.item_texture);
        const vec4 ui_coords = texture.ui_texcoords();
        ImGui::PushID(tool.type.c_str());

        const bool clicked =
            ImGui::ImageButton(tool.type.data(), static_cast<ImTextureID>(texture.get_id()), ImVec2(48, 48),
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
            ImGui::BeginTooltip();
            if (tool.detail.empty()) {
                ImGui::BulletText("%.*s", static_cast<int>(tool.name.size()), tool.name.data());
            } else {
                ImGui::BulletText("%.*s (%.*s)", static_cast<int>(tool.name.size()), tool.name.data(),
                                  static_cast<int>(tool.detail.size()), tool.detail.data());
            }
            ImGui::EndTooltip();
        }
        // for wraping around
        const float next_x = ImGui::GetCursorPosX() + 48.0f + ImGui::GetStyle().ItemSpacing.x;
        const bool fits = next_x <= ImGui::GetContentRegionAvail().x + ImGui::GetCursorPosX();
        if (fits) {
            ImGui::SameLine();
        }

        ImGui::PopID();
    }

    ImGui::EndChild();
}

void InventoryWindow::draw_resource_row(const ResourceItem& item, int id) {
    ImGui::PushID(id);

    const Texture& texture = Texture::get_texture_with_fallback(item.item_texture);
    const vec4 ui_coords = texture.ui_texcoords();

    const bool is_consumable = item_definitions.at(item.type).is_consumable;

    ImGui::BeginChild(id + 1, ImVec2(48, 48), false, ImGuiWindowFlags_NoScrollbar);
    const ImVec2 image_pos = ImGui::GetCursorPos();
    bool clicked = false;
    if (is_consumable) {
        clicked = ImGui::ImageButton(item.type.data(), static_cast<ImTextureID>(texture.get_id()), ImVec2(48, 48),
                                     ImVec2(ui_coords.x, ui_coords.y), ImVec2(ui_coords.z, ui_coords.w));
    } else {
        ImGui::Image(static_cast<ImTextureID>(texture.get_id()), ImVec2(48, 48), ImVec2(ui_coords.x, ui_coords.y),
                     ImVec2(ui_coords.z, ui_coords.w));
    }

    if (clicked) {
        g_player.consume_item(item.type);
    }

    if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenOverlapped)) {
        ImGui::BeginTooltip();
        ImGui::Text("%.*s", static_cast<int>(item.name.size()), item.name.data());
        if (!item.tooltip.empty()) {
            ImGui::Text("%.*s", static_cast<int>(item.tooltip.size()), item.tooltip.data());
        }
        if (is_consumable) {
            ImGui::TextDisabled("Click to consume");
        }
        ImGui::EndTooltip();
    }
    char count_text[32];
    std::snprintf(count_text, sizeof(count_text), "x%d", item.count);

    const ImVec2 text_size = ImGui::CalcTextSize(count_text);
    const ImVec2 text_pos_local =
        ImVec2(image_pos.x + 48.f - text_size.x - 2.f, image_pos.y + 48.f - text_size.y - 1.f);
    const ImVec2 window_pos = ImGui::GetWindowPos();
    const ImVec2 text_pos = ImVec2(window_pos.x + text_pos_local.x, window_pos.y + text_pos_local.y);
    const ImVec2 bg_min = ImVec2(text_pos.x - 2.f, text_pos.y - 1.f);
    const ImVec2 bg_max = ImVec2(text_pos.x + text_size.x + 2.f, text_pos.y + text_size.y + 1.f);

    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    draw_list->AddRectFilled(bg_min, bg_max, IM_COL32(0, 0, 0, 64), 2.f);
    draw_list->AddText(text_pos, IM_COL32(255, 255, 255, 255), count_text);

    ImGui::EndChild();
    ImGui::Indent(48.f);

    const auto current_pos = ImGui::GetCursorPos();
    const auto row_width = ImGui::GetContentRegionMax().x;
    const float next_x = ImGui::GetCursorPosX() + 96.f + ImGui::GetStyle().ItemSpacing.x;
    const bool fits = next_x < row_width;
    if (fits) {
        ImGui::SameLine();
    } else {
        ImGui::Unindent(current_pos.x - 8.f);
    }

    // ImGui::SameLine();
    // TODO(Leave)(peyton): Add drop functionality and re-enable this button
    // ImGui::TableSetColumnIndex(1);
    //  if (ImGui::SmallButton("Drop")) {
    //      logger.info(std::string("Drop ") + std::string(item.name) +
    //                  " button clicked!");
    //  }
    ImGui::PopID();
}

std::vector<InventoryWindow::ResourceItem> InventoryWindow::get_resources() {
    const auto& items = g_player.inventory().items;
    std::vector<ResourceItem> out;
    out.reserve(items.size());

    for (const auto& [item_type, amount] : items) {
        const ItemDefinition& item_definition = item_definitions[item_type];
        if (item_definition.is_equipable) {
            continue;
        }

        out.push_back(ResourceItem{item_type, item_definition.clean_name, amount, item_definition.tooltip,
                                   "icons/" + to_snake_case(std::string(item_definition.clean_name))});
    }

    return out;
}

std::vector<InventoryWindow::ToolItem> InventoryWindow::get_tools() {
    const auto& items = g_player.inventory().items;
    std::vector<ToolItem> out;
    out.reserve(items.size());

    for (const auto& [item_type, amount] : items) {
        const ItemDefinition& item_definition = item_definitions[item_type];
        if (!item_definition.is_equipable) {
            continue;
        }

        out.push_back(ToolItem{item_type, item_definition.clean_name, item_definition.tooltip,
                               "icons/" + to_snake_case(std::string(item_definition.clean_name))});
    }

    return out;
}
