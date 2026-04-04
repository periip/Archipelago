#include "repair_system.hpp"

#include "../render/ui/crafting_window.hpp"
#include "core/common.hpp"
#include "core/ecs/registry.hpp"
#include "core/player.hpp"
#include "core/sound_engine.hpp"
#include "imgui.h"
#include "puzzle/music_memory_puzzle_system.hpp"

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
    // cannot repair the bridge if the music puzzle is not finished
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

    // check player meets all prereqs
    for (const ItemType& item_prereq : rep.prereq_items) {
        if (!g_player.has_items(item_prereq)) {
            return;
        }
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
    SoundEngine::get_instance()->play_sound("world/build_bridge", 0.75f);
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
    // Only show repair UI after the music puzzle is completed
    repair_window.set_target(current_target);
    repair_window.draw_contents();
}

std::string RepairSystem::get_system_name() {
    return "RepairSystem";
}
