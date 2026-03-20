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

void RepairWindow::set_target(std::optional<Entity> entity) {
    target_entity = entity;
}

// get coords to draw window above entity
vec2 RepairWindow::world_to_screen(const vec2& world_pos) {
    RenderSystem* renderer = RenderSystem::get_instance();
    const float w = static_cast<float>(renderer->get_window_width());
    const float h = static_cast<float>(renderer->get_window_height());
    const float aspect = w / h;

    mat4 view = mat4(1.f);
    view[3] = vec4(-g_player.transform().position, 0.f, 1.f);
    const mat4 proj = g_player.get_projection_matrix(aspect);
    const vec4 clip = proj * view * vec4(world_pos, 0.f, 1.f);
    const vec2 ndc = vec2(clip.x / clip.w, clip.y / clip.w);

    return vec2((ndc.x * 0.5f + 0.5f) * w, (1.f - (ndc.y * 0.5f + 0.5f)) * h);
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
    Repairable& rep = registry.repairables.get(entity);

    const vec2 screen_pos = world_to_screen(registry.transforms.get(entity).position);

    ImGui::SetNextWindowPos(ImVec2(screen_pos.x, screen_pos.y - 10.f), ImGuiCond_Always, ImVec2(0.5f, 1.f));
    ImGui::SetNextWindowSize(ImVec2(0.f, 0.f), ImGuiCond_Always);
    ImGui::SetNextWindowBgAlpha(0.75f);

    ImGui::Begin("##repair", nullptr,
                 ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
                     ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_NoCollapse |
                     ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoInputs |
                     ImGuiWindowFlags_AlwaysAutoResize);

    if (rep.repaired) {
        ImGui::TextColored(repaired_color, "Already repaired!");
        ImGui::End();
        return;
    }

    ImGui::Text("%s", rep.label.c_str());
    ImGui::Separator();
    ImGui::Spacing();
    ImGui::TextColored(requirements_header_color, "Requires:");

    bool can_repair = true;
    for (const CraftingEntry& req : rep.requirements) {
        CraftingWindow::draw_requirement(req);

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

    if (can_repair) {
        ImGui::TextColored(requirement_ok_color, "[E] Repair");
    } else {
        ImGui::TextColored(requirement_missing_color, "Missing materials");
    }

    ImGui::End();
}
