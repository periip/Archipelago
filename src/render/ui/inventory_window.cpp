#include "inventory_window.hpp"

#include "core/player.hpp"
#include "imgui.h"
#include "systems/render_system.hpp"

namespace {
const ImVec4 resources_header_color = ImVec4(1.0f, 1.0f, 0.0f, 1.0f);
const ImVec4 tools_header_color = ImVec4(0.5f, 0.8f, 1.0f, 1.0f);
}  // namespace

void InventoryWindow::initialize() {
    initialize_window("Inventory", "This is the Inventory window!", GLFW_KEY_Q);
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

    if (ImGui::BeginTable("ResourceTable", 2, ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_RowBg)) {
        ImGui::TableSetupColumn("Resource", ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableSetupColumn("Action", ImGuiTableColumnFlags_WidthFixed, 60.0f);

        for (size_t i = 0; i < resources.size(); ++i) {
            draw_resource_row(resources[i], static_cast<int>(i));
        }

        ImGui::EndTable();
    }

    ImGui::EndChild();
}

void InventoryWindow::draw_tools() {
    ImGui::TextColored(tools_header_color, "Tools");

    ImGui::BeginChild("ToolList", ImVec2(0, 100), true);

    for (const ToolItem& tool : tools) {
        const Texture& texture = RenderSystem::get_instance()->query_texture(tool.item_texture);
        const vec4 ui_coords = texture.ui_texcoords();

        ImGui::Image(static_cast<ImTextureID>(texture.get_id()), ImVec2(48, 48), ImVec2(ui_coords.x, ui_coords.y),
                     ImVec2(ui_coords.z, ui_coords.w));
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
    }

    ImGui::EndChild();
}

void InventoryWindow::draw_resource_row(const ResourceItem& item, int id) {
    ImGui::PushID(id);

    ImGui::TableNextRow();

    ImGui::TableSetColumnIndex(0);

    const Texture& texture = RenderSystem::get_instance()->query_texture(item.item_texture);
    const vec4 ui_coords = texture.ui_texcoords();

    const ImVec2 image_pos = ImGui::GetCursorPos();
    ImGui::Image(static_cast<ImTextureID>(texture.get_id()), ImVec2(48, 48), ImVec2(ui_coords.x, ui_coords.y),
                 ImVec2(ui_coords.z, ui_coords.w));
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenOverlapped)) {
        ImGui::BeginTooltip();
        ImGui::Text("%.*s", static_cast<int>(item.name.size()), item.name.data());
        if (!item.tooltip.empty()) {
            ImGui::Text("%.*s", static_cast<int>(item.tooltip.size()), item.tooltip.data());
        }
        ImGui::EndTooltip();
    }
    const ImVec2 next_pos = ImGui::GetCursorPos();
    ImGui::SetCursorPos(ImVec2(image_pos.x + 24, image_pos.y + 24));
    ImGui::SetNextWindowBgAlpha(0.25f);
    ImGui::SetNextWindowSize(ImVec2(32.0, 24.0));
    ImGui::PushID(id + 1);
    ImGui::BeginChild(id + 1, ImVec2(0.0, 0.0), false, ImGuiWindowFlags_NoScrollbar);
    ImGui::Text("x%d", item.count);
    ImGui::EndChild();
    ImGui::PopID();
    // TODO(peyton): Add drop functionality and re-enable this button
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

        out.push_back(ResourceItem{item_definition.clean_name, amount, item_definition.tooltip,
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

        out.push_back(ToolItem{item_definition.clean_name, item_definition.tooltip,
                               "icons/" + to_snake_case(std::string(item_definition.clean_name))});
    }

    return out;
}
