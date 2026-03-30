#include "inventory_window.hpp"

#include <cstdio>

#include "core/player.hpp"
#include "imgui.h"
#include "render/texture.hpp"
#include "systems/render_system.hpp"

namespace {
const ImVec4 resources_header_color = ImVec4(1.0f, 1.0f, 0.0f, 1.0f);
const ImVec4 tools_header_color = ImVec4(0.5f, 0.8f, 1.0f, 1.0f);
constexpr float item_tile_size = 48.0f;
constexpr float resource_slot_width = 96.0f;
constexpr float section_vertical_padding = 4.0f;
constexpr float section_padding_total = section_vertical_padding * 2.0f;
constexpr float min_window_width = 96.0f;
constexpr float min_window_height_base = 200.0f;
constexpr float header_spacing_budget = 120.0f;

float calculate_wrapped_grid_height(const std::size_t item_count, float available_width, float slot_width,
                                    float row_height) {
    if (item_count == 0) {
        return row_height;
    }

    const float tile_width_with_spacing = slot_width + ImGui::GetStyle().ItemSpacing.x;
    int columns = static_cast<int>((available_width + ImGui::GetStyle().ItemSpacing.x) / tile_width_with_spacing);
    if (columns < 1) {
        columns = 1;
    }

    const int rows = static_cast<int>((item_count + static_cast<std::size_t>(columns) - 1) / columns);
    return static_cast<float>(rows) * row_height + (static_cast<float>(rows) - 1) * ImGui::GetStyle().ItemSpacing.y;
}
}  // namespace

void InventoryWindow::initialize() {
    initialize_window("Inventory", "", GLFW_KEY_Q);
    min_size = ImVec2(min_window_width, min_window_height_base);
    default_size = ImVec2(48.f * 8.f, 0.0f);
}

void InventoryWindow::draw_contents() {
    resources = get_resources();
    tools = get_tools();
    update_dynamic_min_size();
    draw_resources();
    ImGui::Spacing();
    draw_tools();
}

void InventoryWindow::draw_resources() {
    ImGui::TextColored(resources_header_color, "Resources");

    const ImVec2 child_padding = ImVec2(ImGui::GetStyle().WindowPadding.x, section_vertical_padding);
    const float available_width = ImGui::GetContentRegionAvail().x;
    const float child_content_width = std::max(1.0f, available_width - child_padding.x * 2.0f);
    const float resources_height =
        calculate_wrapped_grid_height(resources.size(), child_content_width, resource_slot_width, item_tile_size) +
        section_padding_total;
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, child_padding);
    ImGui::BeginChild("ResourceList", ImVec2(0, resources_height), true);

    for (size_t i = 0; i < resources.size(); ++i) {
        draw_resource_row(resources[i], static_cast<int>(i));
    }

    ImGui::EndChild();
    ImGui::PopStyleVar();
}

void InventoryWindow::draw_tools() {
    ImGui::TextColored(tools_header_color, "Tools");

    const ImGuiStyle& style = ImGui::GetStyle();
    const float tool_button_width = item_tile_size + style.FramePadding.x * 2.0f;
    const float tool_button_height = item_tile_size + style.FramePadding.y * 2.0f;
    const ImVec2 child_padding = ImVec2(style.WindowPadding.x, section_vertical_padding);
    const float available_width = ImGui::GetContentRegionAvail().x;
    const float child_content_width = std::max(1.0f, available_width - child_padding.x * 2.0f);
    const float tools_height =
        calculate_wrapped_grid_height(tools.size(), child_content_width, tool_button_width, tool_button_height) +
        section_padding_total;
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, child_padding);
    ImGui::BeginChild("ToolList", ImVec2(0, tools_height), true);

    for (const ToolItem& tool : tools) {
        const Texture& texture = RenderSystem::get_instance()->query_texture(tool.item_texture);
        const vec4 ui_coords = texture.ui_texcoords();
        ImGui::PushID(tool.type.c_str());

        const bool clicked = ImGui::ImageButton("ToolButton", static_cast<ImTextureID>(texture.get_id()),
                                                ImVec2(item_tile_size, item_tile_size),
                                                ImVec2(ui_coords.x, ui_coords.y), ImVec2(ui_coords.z, ui_coords.w));
        if (clicked) {
            g_player.equip_item(tool.type);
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
        const auto row_width = ImGui::GetContentRegionMax().x;
        const float next_x = ImGui::GetCursorPosX() + tool_button_width + style.ItemSpacing.x;
        const bool fits = next_x < row_width;
        if (fits) {
            ImGui::SameLine();
        }

        ImGui::PopID();
    }

    ImGui::EndChild();
    ImGui::PopStyleVar();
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

void InventoryWindow::update_dynamic_min_size() {
    const float available_width = ImGui::GetContentRegionAvail().x;
    if (available_width <= 0.0f) {
        return;
    }

    const ImGuiStyle& style = ImGui::GetStyle();
    const float child_content_width = std::max(1.0f, available_width - style.WindowPadding.x * 2.0f);
    const float tool_button_width = item_tile_size + style.FramePadding.x * 2.0f;
    const float tool_button_height = item_tile_size + style.FramePadding.y * 2.0f;
    const float resources_height =
        calculate_wrapped_grid_height(resources.size(), child_content_width, resource_slot_width, item_tile_size) +
        section_padding_total;
    const float tools_height =
        calculate_wrapped_grid_height(tools.size(), child_content_width, tool_button_width, tool_button_height) +
        section_padding_total;
    const float min_height = resources_height + tools_height + header_spacing_budget;

    min_size = ImVec2(min_window_width, std::max(min_window_height_base, min_height));
}
