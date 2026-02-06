#include "inventory_window.hpp"

#include "imgui.h"

void InventoryWindow::initialize() {
    logger = Logger("InventoryWindow");
}

void InventoryWindow::draw(bool& open) {
    ImGui::Begin("Inventory", &open);
    ImGui::Text("This is the Inventory window!");
    ImGui::Text("Press 'I' again to close");
    ImGui::Separator();
    // Raw materials:
    ImGui::TextColored(ImVec4(1.0f, 1.0f, 0.0f, 1.0f),
                       "Resources: #");  // yellow

    // Begin scrollable child window
    ImGui::BeginChild("ResourceList", ImVec2(0, 200),
                      true);  // if content exceeds 200px, scroller shows up

    // List of resources
    ImGui::BulletText("Wood: 12");
    ImGui::SameLine(ImGui::GetContentRegionAvail().x -
                    50);  // positioned from right
    if (ImGui::SmallButton("Drop##wood")) {
        logger.info("Drop Wood button clicked!");
    }
    ImGui::BulletText("Stone: 8");
    ImGui::SameLine(ImGui::GetContentRegionAvail().x - 50);
    if (ImGui::SmallButton("Drop##stone")) {
        logger.info("Drop Stone button clicked!");
    }
    ImGui::BulletText("Iron: 3");
    ImGui::SameLine(ImGui::GetContentRegionAvail().x - 50);
    if (ImGui::SmallButton("Drop##iron")) {
        logger.info("Drop Iron button clicked!");
    }
    ImGui::BulletText("Berry: 6");
    ImGui::SameLine(ImGui::GetContentRegionAvail().x - 50);
    if (ImGui::SmallButton("Drop##berry")) {
        logger.info("Drop Berry button clicked!");
    }
    ImGui::BulletText("Fiber: 2");
    ImGui::SameLine(ImGui::GetContentRegionAvail().x - 50);
    if (ImGui::SmallButton("Drop##fiber")) {
        logger.info("Drop Fiber button clicked!");
    }
    ImGui::BulletText("Coconut: 1");
    ImGui::SameLine(ImGui::GetContentRegionAvail().x - 50);
    if (ImGui::SmallButton("Drop##coconut")) {
        logger.info("Drop Coconut button clicked!");
    }
    ImGui::BulletText("Coal: 4");
    ImGui::SameLine(ImGui::GetContentRegionAvail().x - 50);
    if (ImGui::SmallButton("Drop##coal")) {
        logger.info("Drop Coal button clicked!");
    }
    ImGui::BulletText("Unobtainium: 0(hmmmm...)");
    ImGui::SameLine(ImGui::GetContentRegionAvail().x - 50);
    if (ImGui::SmallButton("Drop##unobtainium")) {
        logger.info("Drop Unobtainium button clicked!");
    }
    ImGui::BulletText("Suspicious goo: 88");
    ImGui::SameLine(ImGui::GetContentRegionAvail().x - 50);
    if (ImGui::SmallButton("Drop##suspiciousgoo")) {
        logger.info("Drop Suspicious goo button clicked!");
    }
    ImGui::BulletText("Weird paper: 1");
    ImGui::SameLine(ImGui::GetContentRegionAvail().x - 50);
    if (ImGui::SmallButton("Drop##weird paper")) {
        logger.info("Drop Weird paper button clicked!");
    }
    ImGui::BulletText("Wolve skin: 6");
    ImGui::SameLine(ImGui::GetContentRegionAvail().x - 50);
    if (ImGui::SmallButton("Drop##wolveskin")) {
        logger.info("Drop Wolve skin button clicked!");
    }
    ImGui::BulletText("Flower: 9");
    ImGui::SameLine(ImGui::GetContentRegionAvail().x - 50);
    if (ImGui::SmallButton("Drop##flower")) {
        logger.info("Drop Flower button clicked!");
    }

    ImGui::EndChild();  // End scrollable region

    ImGui::Spacing();

    // Tools:
    ImGui::TextColored(ImVec4(0.5f, 0.8f, 1.0f, 1.0f),
                       "Tools: #");  // light-blue
    ImGui::BeginChild("ToolList", ImVec2(0, 100), true);

    ImGui::BulletText(
        "Wooden Axe (Durability(? maybe no Durability?): "
        "45/100)");
    ImGui::BulletText("Stone Pickaxe (Durability: 78/100)");
    ImGui::BulletText("Yeti Waterbottle (Durability: 67/100)");

    ImGui::EndChild();

    ImGui::Spacing();
    ImGui::Separator();

    ImGui::End();
}
