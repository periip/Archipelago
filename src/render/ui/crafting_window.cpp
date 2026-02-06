#include "crafting_window.hpp"

#include "imgui.h"

void CraftingWindow::initialize() {
    logger = Logger("CraftingWindow");
}

void CraftingWindow::draw(bool& draw) {
    ImGui::Begin("Crafting Menu", &draw);
    ImGui::Text("This is the Crafting window!");
    ImGui::Text("Press 'C' again to close");
    ImGui::Separator();

    // Recipe 1:
    ImGui::Text("Wooden Axe");
    ImGui::Indent();
    ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1.0f),
                       "Requires:");  // light gray
    ImGui::BulletText("Wood x5/5");
    if (ImGui::Button("Craft Wooden Axe!")) {
        logger.info("Crafting Wooden Axe!");
    }
    ImGui::Unindent();

    ImGui::Spacing();
    ImGui::Separator();

    // Recipe 2:
    ImGui::Text("Stone Pickaxe");
    ImGui::Indent();
    ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1.0f),
                       "Requires: ");  // light gray
    ImGui::BulletText("Wood x3/5");
    ImGui::BulletText("Stone x10/8");
    // disabled button example
    // if (ImGui::Button("Craft Stone Pickaxe!")) {
    //     logger.info("Crafting Stone Pickaxe!");
    // }
    ImGui::BeginDisabled();  // Makes next widgets grayed out
    if (ImGui::Button("Craft Stone Pickaxe (Not enough resources)")) {
        // This won't be clicked while disabled
    }
    ImGui::EndDisabled();
    ImGui::Unindent();

    ImGui::Spacing();
    ImGui::Separator();

    ImGui::End();
}
