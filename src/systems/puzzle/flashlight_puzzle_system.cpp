#include "flashlight_puzzle_system.hpp"

#include "core/ecs/components.hpp"
#include "core/randomizer.hpp"
#include "systems/creatures/creatures_system.hpp"

FlashlightPuzzleSystem::FlashlightPuzzleSystem() {
    initialize(0);
}

void FlashlightPuzzleSystem::initialize(int a_priority) {
    BasePuzzleSystem::initialize(a_priority, &registry.flashlight_controllers);
    logger = Logger("FlashlightPuzzleSystem", LoggerCategory::Puzzle);
}

void FlashlightPuzzleSystem::handle_controller(float /*dt*/, const Entity& entity, FlashlightController& controller) {
    if (registry.finished_puzzles.has(entity)) {
        return;
    }

    bool chest_looted = true;
    for (auto child : controller.children) {
        if (registry.flashlight_blocks.has(child)) {
            chest_looted = false;
            break;
        }
    }

    if (chest_looted) {
        registry.finished_puzzles.emplace(entity);
    }
}

Entity FlashlightPuzzleSystem::create_puzzle(const vec2& position) {
    auto controller_entity = Entity();
    registry.flashlight_controllers.emplace(controller_entity);
    registry.transforms.emplace(controller_entity, Transform(position, 0.f, vec2(1.f)));

    int correct_chest = Randomizer::get_instance()->get_random_int(0, NUM_CHESTS - 1);
    const auto& def = creature_definitions["MIMIC"];
    for (int i = 0; i < NUM_CHESTS; ++i) {
        float angle = Randomizer::get_random_float(0.f, 2 * M_PI);
        vec2 offset = vec2(cos(angle), sin(angle)) * static_cast<float>(PUZZLE_RADIUS);
        const auto block_entity = CreatureSystem::get_instance()->spawn_creature(position + offset, "MIMIC");
        if (i == correct_chest) {
            registry.flashlight_blocks.emplace(block_entity);
            registry.loot_tables.remove(block_entity);
            registry.loot_tables.insert(block_entity, LootTable{std::vector<DropEntry>{{"FLASHLIGHT", 1, 1, 1.f}}});
        }
    }
    return controller_entity;
}

std::string FlashlightPuzzleSystem::get_system_name() {
    return "FlashlightPuzzleSystem";
}

void FlashlightPuzzleSystem::reset(const Entity& entity, FlashlightController& controller) {
    for (const auto& block_entity : controller.children) {
        registry.remove_all_components_of(block_entity);
    }
    registry.remove_all_components_of(entity);
}
