#include "crafting_window.hpp"

#include "imgui.h"

namespace {
const ImVec4 requirements_header_color = ImVec4(0.7f, 0.7f, 0.7f, 1.0f);
const ImVec4 requirement_ok_color = ImVec4(0.3f, 0.9f, 0.3f, 1.0f);
const ImVec4 requirement_missing_color = ImVec4(0.9f, 0.4f, 0.4f, 1.0f);
}  // namespace

void CraftingWindow::initialize() {
    logger = Logger("CraftingWindow", LoggerCategory::Render);

    // TODO: Fetch from crafting system backend
    recipes = {
        {"Wooden Axe", {{"Wood", 5, 5}}},
        {"Stone Pickaxe", {{"Wood", 3, 5}, {"Stone", 10, 8}}},
    };
}

void CraftingWindow::draw(bool& draw) {
    ImGui::Begin("Crafting Menu", &draw);
    ImGui::Text("This is the Crafting window!");
    ImGui::Text("Press 'C' again to close");
    ImGui::Separator();
    draw_recipes();

    ImGui::End();
}

void CraftingWindow::draw_recipes() {
    for (size_t i = 0; i < recipes.size(); ++i) {
        if (i > 0) {
            ImGui::Spacing();
            ImGui::Separator();
        }
        draw_recipe(recipes[i], static_cast<int>(i));
    }
}

void CraftingWindow::draw_recipe(const Recipe& recipe, int id) {
    ImGui::PushID(id);

    ImGui::TextUnformatted(recipe.name.c_str());
    ImGui::Indent();
    ImGui::TextColored(requirements_header_color, "Requires:");

    for (const Requirement& requirement : recipe.requirements) {
        draw_requirement(requirement);
    }

    const bool can_craft_recipe = can_craft(recipe);
    const char* suffix = can_craft_recipe ? "!" : " (Not enough resources)";
    const std::string button_label = "Craft " + recipe.name + suffix;

    ImGui::BeginDisabled(!can_craft_recipe);
    if (ImGui::Button(button_label.c_str())) {
        logger.info("Crafting " + recipe.name + "!");
    }
    ImGui::EndDisabled();

    ImGui::Unindent();

    ImGui::PopID();
}

void CraftingWindow::draw_requirement(const Requirement& requirement) {
    const bool has_enough = requirement.have >= requirement.need;
    const ImVec4 color =
        has_enough ? requirement_ok_color : requirement_missing_color;

    ImGui::Bullet();
    ImGui::SameLine();
    ImGui::TextColored(color, "%s x%d/%d", requirement.name.c_str(),
                       requirement.have, requirement.need);
}

bool CraftingWindow::can_craft(const Recipe& recipe) const {
    for (const Requirement& requirement : recipe.requirements) {
        if (requirement.have < requirement.need) {
            return false;
        }
    }
    return true;
}
