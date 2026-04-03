#include "flashlight_puzzle_system.hpp"

#include "core/ecs/components.hpp"
#include "core/randomizer.hpp"
#include "core/world_init.hpp"
#include "render/sprite_handler.hpp"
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
    auto& controller = controllers->emplace(controller_entity);
    registry.transforms.emplace(controller_entity, Transform(position, 0.f, vec2(1.f)));
    registry.saveables.emplace(controller_entity);

    const int correct_chest = Randomizer::get_instance()->get_random_int(0, NUM_CHESTS - 1);
    const auto& def = creature_definitions["MIMIC"];
    const float angle_offset = 2.f * static_cast<float>(M_PI) / static_cast<float>(NUM_CHESTS);
    for (int i = 0; i < NUM_CHESTS; ++i) {
        const float angle = Randomizer::get_random_float(angle_offset * static_cast<float>(i) - angle_offset / 4.f,
                                                         angle_offset * static_cast<float>(i) + angle_offset / 4.f);
        const vec2 offset = vec2(cos(angle), sin(angle)) * static_cast<float>(PUZZLE_RADIUS);
        const std::vector<DropEntry> drops = {{"FLASHLIGHT", 1, 1, 1.f}};
        const auto block_entity = i == correct_chest
                                      ? create_chest(position + offset, drops)
                                      : CreatureSystem::get_instance()->spawn_creature(position + offset, "MIMIC");
        // Random flipping
        registry.transforms.get(block_entity).scale.x =
            def.scale * (Randomizer::get_instance()->get_random_int(0, 2) ? 1.f : -1.f);
        if (i == correct_chest) {
            registry.flashlight_blocks.emplace(block_entity);
        } else {
            assert(registry.animates.has(block_entity));
            assert(registry.sprites.has(block_entity));
            registry.animates.get(block_entity).timer = Randomizer::get_random_float(0.f, def.anim_interval);
            SpriteHandler::set_frame_of_sprite(registry.sprites.get(block_entity), Randomizer::get_random_int(0, 3));
        }
        controller.children.emplace_back(block_entity);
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
