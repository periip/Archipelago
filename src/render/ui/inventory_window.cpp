#include "inventory_window.hpp"

#include "core/player.hpp"
#include "imgui.h"

namespace {
const ImVec4 resources_header_color = ImVec4(1.0f, 1.0f, 0.0f, 1.0f);
const ImVec4 tools_header_color = ImVec4(0.5f, 0.8f, 1.0f, 1.0f);
}  // namespace

void InventoryWindow::initialize() {
    logger = Logger("InventoryWindow", LoggerCategory::Render);
}

void InventoryWindow::draw(bool& open) {
    resources = get_resources();
    tools = get_tools();

    ImGui::Begin("Inventory", &open);
    ImGui::Text("This is the Inventory window!");
    ImGui::Text("Press 'Q' again to close");
    ImGui::Separator();
    draw_resources();
    ImGui::Spacing();
    draw_tools();

    ImGui::End();
}

void InventoryWindow::draw_resources() {
    ImGui::TextColored(resources_header_color, "Resources");

    ImGui::BeginChild("ResourceList", ImVec2(0, 200),
                      true);  // if content exceeds 200px, scroller shows up

    if (ImGui::BeginTable(
            "ResourceTable", 2,
            ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_RowBg)) {
        ImGui::TableSetupColumn("Resource", ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableSetupColumn("Action", ImGuiTableColumnFlags_WidthFixed,
                                60.0f);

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
        if (tool.detail.empty()) {
            ImGui::BulletText("%.*s", tool.name.size(), tool.name.data());
        } else {
            ImGui::BulletText("%.*s (%.*s)", tool.name.size(), tool.name.data(),
                              tool.detail.size(), tool.detail.data());
        }
    }

    ImGui::EndChild();
}

void InventoryWindow::draw_resource_row(const ResourceItem& item, int id) {
    ImGui::PushID(id);

    ImGui::TableNextRow();
    ImGui::TableSetColumnIndex(0);
    ImGui::Bullet();
    ImGui::SameLine();

    ImGui::Text("%.*s: %d", static_cast<int>(item.name.size()),
                item.name.data(), item.count);
    if (!item.tooltip.empty() && ImGui::IsItemHovered()) {
        ImGui::SetTooltip("%.*s", static_cast<int>(item.tooltip.size()),
                          item.tooltip.data());
    }

    // TODO: Add drop functionality and re-enable this button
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

        out.push_back(ResourceItem{
            .name = item_definition.clean_name,
            .count = amount,
            .tooltip = item_definition.tooltip,
        });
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

        out.push_back(ToolItem{.name = item_definition.clean_name,
                               .detail = item_definition.tooltip});
    }

    return out;
}
