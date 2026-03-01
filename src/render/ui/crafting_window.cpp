#include "crafting_window.hpp"

#include "core/ecs/item_definitions.hpp"
#include "core/player.hpp"
#include "imgui.h"
#include "systems/render_system.hpp"

namespace {
const ImVec4 requirements_header_color = ImVec4(0.7f, 0.7f, 0.7f, 1.0f);
const ImVec4 requirement_ok_color = ImVec4(0.3f, 0.9f, 0.3f, 1.0f);
const ImVec4 requirement_missing_color = ImVec4(0.9f, 0.4f, 0.4f, 1.0f);
}  // namespace

void CraftingWindow::initialize() {
    logger = Logger("CraftingWindow", LoggerCategory::Render);

    recipes.reserve(MAX_ITEMS);
    for (int i = 0; i < MAX_ITEMS; ++i) {
        if (item_definitions[i].recipe.empty()) {
            continue;
        }
        recipes.push_back(
            Recipe{static_cast<ItemType>(i), item_definitions[i].clean_name, &item_definitions[i].recipe});
    }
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
    ImGui::TextUnformatted("Craftable");
    ImGui::Separator();
    int id = 0;
    bool any_craftable = false;

    for (const Recipe& recipe : recipes) {
        if (!g_player.can_craft(recipe.type)) {
            continue;
        }
        if (any_craftable) {
            ImGui::Spacing();
            ImGui::Separator();
        }
        draw_recipe(recipe, id++);
        any_craftable = true;
    }
    if (!any_craftable) {
        ImGui::TextDisabled("No recipes are currently craftable.");
    }

    ImGui::Spacing();
    ImGui::Spacing();

    ImGui::TextUnformatted("Missing Resources");
    ImGui::Separator();
    bool any_missing = false;
    for (const Recipe& recipe : recipes) {  // hide the recipe that the player has not unlocked yet
        if (g_player.can_craft(recipe.type) || !g_player.available_recipe.count(recipe.type)) {
            continue;
        }
        if (any_missing) {
            ImGui::Spacing();
            ImGui::Separator();
        }
        draw_recipe(recipe, id++);
        any_missing = true;
    }
    if (!any_missing) {
        ImGui::TextDisabled("All recipes are craftable.");
    }
}

void CraftingWindow::draw_recipe(const Recipe& recipe, int id) {
    ImGui::PushID(id);

    ImGui::TextUnformatted(recipe.name.data(), recipe.name.data() + recipe.name.size());
    ImGui::Indent();
    ImGui::TextColored(requirements_header_color, "Requires:");

    for (const CraftingEntry& requirement : *recipe.requirements) {
        draw_requirement(requirement);
    }

    if (g_player.can_craft(recipe.type)) {
        // Draw image
        // const Texture& texture = renderer->query_texture(notification.texture_name);
        // reset_cursor_y();
        // center_relative_vertical(ImGui::GetContentRegionAvail().y, image_height);
        // ImGui::Image(static_cast<ImTextureID>(texture.get_id()), ImVec2(image_width, image_height), ImVec2(0, 1),
        //             ImVec2(1, 0), transparent_color, ImVec4(0, 0, 0, 0));
        // ImGui::SameLine();  // imgui returns to the same cursorY after sameline

        // TODO(peyton): Support holding more than one stack of an item
        // If we already have this item we cannot craft it so disable the
        // crafting button
        const bool already_has = g_player.inventory().items.find(recipe.type) != g_player.inventory().items.end();
        ImGui::BeginDisabled(already_has);
        const bool clicked = ImGui::Button("Craft");

        const Texture& texture = RenderSystem::get_instance()->query_texture("icons/tool/wooden_axe");

        ImGui::ImageButton("Test", static_cast<ImTextureID>(texture.get_id()), ImVec2(32, 32), ImVec2(0.0, 1.0),
                           ImVec2(1.0, 0.0));
        if (already_has && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) {
            ImGui::SetTooltip("You already have this item.");
        }
        if (clicked) {
            logger.info(std::string("Crafting ") + std::string(recipe.name) + "!");
            g_player.craft_item(recipe.type);
        }
        ImGui::EndDisabled();
    }

    ImGui::Unindent();

    ImGui::PopID();
}

void CraftingWindow::draw_requirement(const CraftingEntry& requirement) {
    const auto& inventory_items = g_player.inventory().items;
    const ItemType required_type = requirement.first;
    const int required_amount = requirement.second;
    int current_amount = 0;

    if (const auto it = inventory_items.find(required_type); it != inventory_items.end()) {
        current_amount = it->second;
    }

    const bool has_enough = current_amount >= required_amount;
    const ImVec4 color = has_enough ? requirement_ok_color : requirement_missing_color;
    const std::string_view requirement_name = item_definitions[required_type].clean_name;

    ImGui::Bullet();
    ImGui::SameLine();
    ImGui::TextColored(color, "%.*s x%d/%d", static_cast<int>(requirement_name.size()), requirement_name.data(),
                       current_amount, required_amount);
}
