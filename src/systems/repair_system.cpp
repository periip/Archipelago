#include "repair_system.hpp"

#include "../render/ui/crafting_window.hpp"
#include "core/common.hpp"
#include "core/ecs/item_definitions.hpp"
#include "core/ecs/registry.hpp"
#include "core/event.hpp"
#include "core/player.hpp"
#include "core/sound_engine.hpp"
#include "core/utilities.hpp"
#include "GLFW/glfw3.h"
#include "imgui.h"
#include "systems/render_system.hpp"

namespace {
const ImVec4 header_color = ImVec4(0.7f, 0.7f, 0.7f, 1.0f);
const ImVec4 ok_color = ImVec4(0.3f, 0.9f, 0.3f, 1.0f);
const ImVec4 missing_color = ImVec4(0.9f, 0.4f, 0.4f, 1.0f);
}  // namespace

void RepairSystem::initialize(const int a_priority) {
    key_listener_id = on_key_pressed.listen(this, &RepairSystem::on_key);
    GameSystem<RepairSystem>::initialize(a_priority);
}

RepairSystem::~RepairSystem() {
    if (key_listener_id != -1) {
        on_key_pressed.remove(key_listener_id);
        key_listener_id = -1;
    }
}

// E for repair
void RepairSystem::on_key(const int key, int, const int action, int) {
    if (action != GLFW_PRESS || key != GLFW_KEY_E) {
        return;
    }
    try_repair();
}

void RepairSystem::try_repair() {
    if (!current_target.has_value()) {
        return;
    }

    const Entity entity = current_target.value();
    if (!registry.repairables.has(entity)) {
        return;
    }

    Repairable& rep = registry.repairables.get(entity);
    if (rep.repaired) {
        return;
    }

    // Check all requirements are met
    const auto& items = g_player.inventory().items;
    for (const CraftingEntry& req : rep.requirements) {
        const auto it = items.find(req.first);
        if (it == items.end() || it->second < req.second) {
            return;
        }
    }

    // Consume materials and mark repaired
    for (const CraftingEntry& req : rep.requirements) {
        g_player.remove_items(req.first, req.second);
    }
    rep.repaired = true;
    SoundEngine::get_instance()->play_sound("ui/click");
    logger.info(std::string("Repaired: ") + rep.label);
}

void RepairSystem::step(float /*dt*/) {
    if (g_player.dead()) {
        current_target = std::nullopt;
        return;
    }

    const vec2 player_pos = g_player.transform().position;
    current_target = std::nullopt;
    float nearest_dist = std::numeric_limits<float>::max();

    registry.repairables.for_each([&](const Entity& entity, const Repairable& rep) {
        if (rep.repaired || !registry.transforms.has(entity)) {
            return;
        }
        const float dist = glm::length2(registry.transforms.get(entity).position - player_pos);
        if (dist < rep.interaction_radius && dist < nearest_dist) {
            nearest_dist = dist;
            current_target = entity;
        }
    });
}

void RepairSystem::draw() {
    if (!current_target.has_value()) {
        return;
    }

    const Entity entity = current_target.value();
    if (!registry.repairables.has(entity)) {
        return;
    }

    draw_repair_window(entity, registry.repairables.get(entity));
}

// get coords to draw window above eneity
vec2 RepairSystem::world_to_screen(const vec2& world_pos) {
    RenderSystem* renderer = RenderSystem::get_instance();
    const auto w = static_cast<float>(renderer->get_window_width());
    const auto h = static_cast<float>(renderer->get_window_height());
    const float aspect = w / h;

    mat4 view = mat4(1.f);
    view[3] = vec4(-g_player.transform().position, 0.f, 1.f);
    const mat4 proj = g_player.get_projection_matrix(aspect);
    const vec4 clip = proj * view * vec4(world_pos, 0.f, 1.f);
    const vec2 ndc = vec2(clip.x / clip.w, clip.y / clip.w);

    return vec2((ndc.x * 0.5f + 0.5f) * w, (1.f - (ndc.y * 0.5f + 0.5f)) * h);
}

void RepairSystem::draw_repair_window(Entity entity, Repairable& rep) {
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
        ImGui::TextColored(ok_color, "Already repaired!");
        ImGui::End();
        return;
    }

    ImGui::Text("%s", rep.label.c_str());
    ImGui::Separator();
    ImGui::Spacing();
    ImGui::TextColored(header_color, "Requires:");

    bool can_repair = true;
    for (const CraftingEntry& req : rep.requirements) {
        CraftingWindow::draw_requirement(req);
        const auto& items = g_player.inventory().items;
        const auto it = items.find(req.first);
        if (it == items.end() || it->second < req.second) {
            can_repair = false;
        }
    }

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    if (can_repair) {
        ImGui::TextColored(ok_color, "[E] Repair");
    } else {
        ImGui::TextColored(missing_color, "Missing materials");
    }

    ImGui::End();
}

std::string RepairSystem::get_system_name() {
    return "RepairSystem";
}
