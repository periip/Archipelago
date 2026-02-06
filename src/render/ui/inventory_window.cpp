#include "inventory_window.hpp"

#include "imgui.h"

namespace {
const ImVec4 resources_header_color = ImVec4(1.0f, 1.0f, 0.0f, 1.0f);
const ImVec4 tools_header_color = ImVec4(0.5f, 0.8f, 1.0f, 1.0f);
}  // namespace

void InventoryWindow::initialize() {
    logger = Logger("InventoryWindow", LoggerCategory::Render);

    // TODO: Fetch from the inventory system backend
    resources = {
        {"Wood", 12, ""},
        {"Stone", 8, ""},
        {"Iron", 3, ""},
        {"Berry", 6, ""},
        {"Fiber", 2, ""},
        {"Coconut", 1, ""},
        {"Coal", 4, ""},
        {"Unobtainium", 0, "(hmmmm...)"},
        {"Suspicious goo", 88, ""},
        {"Weird paper", 1, ""},
        {"Wolve skin", 6, ""},
        {"Flower", 9, ""},
    };

    tools = {
        {"Wooden Axe", "Durability: 45/100"},
        {"Stone Pickaxe", "Durability: 78/100"},
        {"Yeti Water bottle", "Durability: 67/100"},
    };
}

void InventoryWindow::draw(bool& open) {
    ImGui::Begin("Inventory", &open);
    ImGui::Text("This is the Inventory window!");
    ImGui::Text("Press 'I' again to close");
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
            ImGui::BulletText("%s", tool.name.c_str());
        } else {
            ImGui::BulletText("%s (%s)", tool.name.c_str(),
                              tool.detail.c_str());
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

    if (item.note.empty()) {
        ImGui::Text("%s: %d", item.name.c_str(), item.count);
    } else {
        ImGui::Text("%s: %d%s", item.name.c_str(), item.count,
                    item.note.c_str());
    }

    ImGui::TableSetColumnIndex(1);
    if (ImGui::SmallButton("Drop")) {
        logger.info("Drop " + item.name + " button clicked!");
    }

    ImGui::PopID();
}
