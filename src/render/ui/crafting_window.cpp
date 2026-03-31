#include "crafting_window.hpp"

#include <algorithm>
#include <cfloat>
#include <cmath>

#include "core/ecs/item_definitions.hpp"
#include "core/player.hpp"
#include "core/sound_engine.hpp"
#include "core/utilities.hpp"
#include "imgui.h"
#include "systems/render_system.hpp"

namespace {
const ImVec4 requirements_header_color = ImVec4(0.7f, 0.7f, 0.7f, 1.0f);
const ImVec4 requirement_ok_color = ImVec4(0.3f, 0.9f, 0.3f, 1.0f);
const ImVec4 requirement_missing_color = ImVec4(0.9f, 0.4f, 0.4f, 1.0f);
constexpr float body_vertical_padding = 4.0f;
}  // namespace

void CraftingWindow::initialize() {
    initialize_window("Crafting Menu", "", GLFW_KEY_C);

    recipes.reserve(item_definitions.size());
    for (const auto& [item_type, definition] : item_definitions) {
        if (definition.recipe.empty()) {
            continue;
        }
        recipes.push_back(Recipe{item_type, definition.clean_name, &definition.recipe});
    }

    min_size = ImVec2(96.f, 96.f);
    default_size = ImVec2(48.f * 8.f, 0.0f);
}

void CraftingWindow::draw_contents() {
    // should we include this information?
    // ImGui::Text("Left Click: Craft Item");
    update_layout();
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(ImGui::GetStyle().WindowPadding.x, body_vertical_padding));
    ImGui::Text("Right Click For More Information");
    draw_recipes();
    ImGui::PopStyleVar();
}

void CraftingWindow::draw_recipes() {
    ImGui::TextUnformatted("Crafting Recipes");
    ImGui::Separator();

    int visible_index = 0;
    bool any_craftable = false;
    for (const Recipe& recipe : recipes) {
        if (!g_player.available_recipe.count(recipe.type)) {
            continue;
        }
        any_craftable = true;

        const int stacks = g_player.inventory().items.find(recipe.type) != g_player.inventory().items.end()
                               ? g_player.inventory().items.at(recipe.type)
                               : 0;
        const bool already_has = stacks >= item_definitions.at(recipe.type).max_stack;

        draw_button(recipe, g_player.can_craft(recipe.type), already_has);
        visible_index++;
        if (visible_index % recipe_columns != 0) {
            ImGui::SameLine();
        }
    }

    if (!any_craftable) {
        ImGui::TextDisabled("No known recipes.");
    }
}

void CraftingWindow::draw_recipe(const Recipe& recipe, int id) {
    ImGui::PushID(id);

    const ItemType required_type = recipe.type;
    const auto path = "items/" + to_snake_case(std::string(item_definitions[required_type].clean_name));
    const Texture& item_texture = Texture::get_texture_with_fallback(path);
    const vec4 ui_coords = item_texture.ui_texcoords();

    ImGui::Image(static_cast<ImTextureID>(item_texture.get_id()), ImVec2(64, 64), ImVec2(ui_coords.x, ui_coords.y),
                 ImVec2(ui_coords.z, ui_coords.w));

    ImGui::SameLine();
    ImGui::TextUnformatted(recipe.name.data(), recipe.name.data() + recipe.name.size());
    ImGui::Indent();
    ImGui::TextColored(requirements_header_color, "Requires:");

    for (const CraftingEntry& requirement : *recipe.requirements) {
        draw_requirement(requirement);
    }

    if (g_player.can_craft(recipe.type)) {
        // TODO(Leave)(peyton): Support holding more than one stack of an item
        // If we already have this item we cannot craft it so disable the
        // crafting button
        const int stacks = g_player.inventory().items.find(recipe.type) != g_player.inventory().items.end()
                               ? g_player.inventory().items.at(recipe.type)
                               : 0;
        const bool already_has = stacks >= item_definitions.at(recipe.type).max_stack;
        ImGui::BeginDisabled(already_has);
        const bool clicked = ImGui::Button("Craft");

        if (already_has && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) {
            ImGui::SetTooltip("You already have this item.");
        }
        if (clicked) {
            SoundEngine::get_instance()->play_sound("ui/click");
            logger.info(std::string("Crafting ") + std::string(recipe.name) + "!");
            g_player.craft_item(recipe.type);
        }
        ImGui::EndDisabled();
    }

    ImGui::Unindent();

    ImGui::PopID();
}

void CraftingWindow::draw_requirement(const CraftingEntry& requirement, bool cut_text) {
    const auto& inventory_items = g_player.inventory().items;

    const ItemType required_type = requirement.first;
    const auto path = "items/" + to_snake_case(std::string(item_definitions[required_type].clean_name));
    const Texture& item_texture = Texture::get_texture_with_fallback(path);
    const vec4 ui_coords = item_texture.ui_texcoords();

    const int required_amount = requirement.second;
    int current_amount = 0;
    if (const auto it = inventory_items.find(required_type); it != inventory_items.end()) {
        current_amount = it->second;
    }

    const bool has_enough = current_amount >= required_amount;
    const ImVec4 color = has_enough ? requirement_ok_color : requirement_missing_color;
    const std::string requirement_name = (cut_text) ? "" : std::string(item_definitions.at(required_type).clean_name);

    if (!cut_text) {
        ImGui::Bullet();
        ImGui::SameLine();
    }
    ImGui::Image(static_cast<ImTextureID>(item_texture.get_id()), ImVec2(24, 24), ImVec2(ui_coords.x, ui_coords.y),
                 ImVec2(ui_coords.z, ui_coords.w));
    ImGui::SameLine();
    ImGui::TextColored(color, "%.*s x%d/%d", static_cast<int>(requirement_name.size()), requirement_name.data(),
                       current_amount, required_amount);
}

void CraftingWindow::draw_locked_recipes() {
    int id = 0;
    for (const auto& [recipe, draw] : locked_recipe) {
        if (draw) {
            ImGui::SetNextWindowSize(ImVec2(0.0, 0.0));
            if (is_open()) {
                ImGui::SetNextWindowBgAlpha(0.8f);
            } else {
                ImGui::SetNextWindowBgAlpha(0.5f);
            }
            ImGui::Begin(&recipe.name.data()['\0'], &locked_recipe[recipe], ImGuiWindowFlags_NoFocusOnAppearing);
            draw_recipe(recipe, id++);
            ImGui::End();
        }
    }
}

void CraftingWindow::reset_locked_recipes() {
    for (auto& [key, val] : locked_recipe) {
        locked_recipe[key] = false;
    }
}

void CraftingWindow::draw_button(const Recipe& recipe, bool can_craft, bool already_has) {
    const ItemDefinition& item = item_definitions.at(recipe.type);
    const auto path = "items/" + to_snake_case(std::string(item.clean_name));
    const Texture& texture = Texture::get_texture_with_fallback(path);
    const vec4 ui_coords = texture.ui_texcoords();

    if (!can_craft || already_has) {
        ImGui::BeginDisabled();
    }
    const bool craft_item =
        ImGui::ImageButton(&item.clean_name.data()['\0'], static_cast<ImTextureID>(texture.get_id()), ImVec2(48, 48),
                           ImVec2(ui_coords.x, ui_coords.y), ImVec2(ui_coords.z, ui_coords.w));
    bool stickynote = false;
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) {
        draw_tooltip(recipe, already_has);
    }

    if (ImGui::IsMouseClicked(ImGuiMouseButton_Right) && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) {
        stickynote = true;
    }

    if (!can_craft || already_has) {
        ImGui::EndDisabled();
    }

    locked_recipe.try_emplace(recipe, false);

    if (stickynote && !locked_recipe[recipe]) {
        locked_recipe[recipe] = true;
    } else if (stickynote && locked_recipe[recipe]) {
        locked_recipe[recipe] = false;
    }

    if (craft_item) {
        logger.info(std::string("Crafting ") + std::string(recipe.name) + "!");
        g_player.craft_item(recipe.type);
    }
}

void CraftingWindow::draw_tooltip(const Recipe& recipe, bool already_has) {
    ImGui::BeginTooltip();
    ImGui::TextUnformatted(recipe.name.data(), recipe.name.data() + recipe.name.size());
    ImGui::Separator();
    if (already_has) {
        ImGui::TextColored(requirement_missing_color, "Already Owned!");
    }
    for (const CraftingEntry& requirement : *recipe.requirements) {
        draw_requirement(requirement, true);
    }
    ImGui::EndTooltip();
}

void CraftingWindow::update_layout() {
    const ImGuiStyle& style = ImGui::GetStyle();
    const float available_width = ImGui::GetContentRegionAvail().x;
    const float icon_width = 48.f;
    const float icon_height = 48.f;
    const float slot_width = icon_width + style.FramePadding.x * 2.0f;
    const float child_content_width = std::max(1.0f, available_width);

    recipe_columns = std::max(1, static_cast<int>(std::floor((child_content_width + style.ItemSpacing.x) /
                                                             (slot_width + style.ItemSpacing.x))));

    int visible_recipes = 0;
    for (const Recipe& recipe : recipes) {
        if (g_player.available_recipe.count(recipe.type)) {
            visible_recipes++;
        }
    }
    const int rows = std::max(1, (visible_recipes + recipe_columns - 1) / recipe_columns);
    const float icon_grid_height =
        static_cast<float>(rows) * icon_height + (static_cast<float>(rows) - 1) * style.ItemSpacing.y;
    const float target_height = icon_grid_height + 150.f + body_vertical_padding * 2.0f;

    min_size = ImVec2(min_size.x, target_height);
    max_size = ImVec2(FLT_MAX, target_height);
    if (std::fabs(ImGui::GetWindowSize().y - target_height) > 0.5f) {
        ImGui::SetWindowSize(ImVec2(ImGui::GetWindowSize().x, target_height));
    }
}
