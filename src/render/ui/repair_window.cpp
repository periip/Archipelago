#include "repair_window.hpp"

#include "core/ecs/registry.hpp"
#include "core/player.hpp"
#include "core/sound_engine.hpp"
#include "core/utilities.hpp"
#include "imgui.h"
#include "render/ui/crafting_window.hpp"
#include "systems/render_system.hpp"

namespace {
const ImVec4 requirements_header_color = ImVec4(0.7f, 0.7f, 0.7f, 1.0f);
const ImVec4 requirement_ok_color = ImVec4(0.3f, 0.9f, 0.3f, 1.0f);
const ImVec4 requirement_missing_color = ImVec4(0.9f, 0.4f, 0.4f, 1.0f);
const ImVec4 repaired_color = ImVec4(0.3f, 0.9f, 0.3f, 1.0f);
}  // namespace

void RepairWindow::initialize() {
    initialize_window("Repair", "Repair nearby objects", -1);
}

void RepairWindow::set_target(std::optional<Entity> entity) {
    target_entity = entity;
    // open close automatically when valid item nearby
    set_open(entity.has_value());
}

void RepairWindow::draw_contents() {
    if (!target_entity.has_value()) {
        return;
    }

    const Entity entity = target_entity.value();
    if (!registry.repairables.has(entity)) {
        return;
    }

    draw_repair_panel(entity);
}

void RepairWindow::draw_repair_panel(Entity entity) {
    Repairable& repairable = registry.repairables.get(entity);

    if (repairable.repaired) {
        ImGui::TextColored(repaired_color, "Already repaired!");
        return;
    }

    ImGui::Text("Repair: %s", repairable.label.c_str());
    ImGui::Separator();
    ImGui::Spacing();

    ImGui::TextColored(requirements_header_color, "Requires:");

    const bool can_repair = true;
    for (const CraftingEntry& req : repairable.requirements) {
        CraftingWindow::draw_requirement(req);

        // Check whether the player has enough of each material.
        const auto& inventory_items = g_player.inventory().items;
        const auto it = inventory_items.find(req.first);
        const int current_amount = (it != inventory_items.end()) ? it->second : 0;
        if (current_amount < req.second) {
            can_repair = false;
        }
    }

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    ImGui::BeginDisabled(!can_repair);
    const bool clicked = ImGui::Button("Repair");

    if (!can_repair && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) {
        ImGui::SetTooltip("You don't have the required materials.");
    }
    ImGui::EndDisabled();

    if (clicked && can_repair) {
        // Consume materials from inventory.
        for (const CraftingEntry& req : repairable.requirements) {
            g_player.remove_items(req.first, req.second);
        }
        repairable.repaired = true;
        SoundEngine::get_instance()->play_sound("ui/click");
        logger.info(std::string("Repaired: ") + repairable.label);
    }
}
