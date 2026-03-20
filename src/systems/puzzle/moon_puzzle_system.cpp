#include "moon_puzzle_system.hpp"

#include "render/anchors.hpp"
#include "render/sprite_handler.hpp"
#include "systems/creatures/creatures_system.hpp"
#include "core/map.hpp"
#include "systems/physics/physics_system.hpp"
#include "systems/cleanup_system.hpp"

MoonPuzzleSystem::MoonPuzzleSystem() {
    initialize(0);
}

void MoonPuzzleSystem::initialize(int a_priority) {
    BasePuzzleSystem::initialize(a_priority, &registry.moon_puzzle_controllers);
    logger = Logger("MoonPuzzleSystem", LoggerCategory::Puzzle);
}

void MoonPuzzleSystem::spawn_nearby(vec2 loc, MoonPuzzleController& controller) {
    const CreatureType ct = SPAWN_POOL[Randomizer::get_instance()->get_random_int(0, SPAWN_POOL.size() - 1)];
    const CreatureDefinition& def = creature_definitions[ct];

    const Entity verify_entity = Entity();
    Transform& t = registry.transforms.emplace(verify_entity, loc, 0.f, vec2(1.f));
    const Collider& col = registry.colliders.insert(verify_entity, Collider{def.aabb, {}});

    const vec2 hitbox_size = vec2(col.box.bottom_right.x - col.box.bottom_left.x, col.box.top_left.y - col.box.bottom_left.y);

    vec2 start_position = t.position;
    for (int attempt = 0; attempt < 20; ++attempt) {
        if (!Map::get_instance()->is_collidable(hitbox_size, t.position) &&
            !PhysicsSystem::get_instance()->check_collisions(verify_entity, t)) {
            const Entity& creature = CreatureSystem::get_instance()->spawn_creature(t.position, ct);
            registry.objective_targets.emplace(creature, controller.controller_id);
            CleanupSystem::get_instance()->to_remove.emplace(verify_entity);
            return;
        }
        const float angle = Randomizer::get_random_float(0.f, 2 * M_PI);
        const float distance = Randomizer::get_random_float(1.0f, 10.f);
        t.position = start_position + vec2(cos(angle) * distance, sin(angle) * distance);
    }
    logger.info("Failed to Spawn");
}

int MoonPuzzleSystem::check_objectives(MoonPuzzleController& controller) {
    int count = 0;
    for (const auto& objective : registry.objective_targets.components) {
        if (objective.controller_id == controller.controller_id) {
            count++;
        }
    }
    return count;
}

void MoonPuzzleSystem::handle_controller(float dt, const Entity& entity, MoonPuzzleController& controller) {
    if (controller.is_completed) {
        return;
    }

    if (registry.nearbys.has(entity)) {
        //if (!controller.is_activated) {
        //    logger.debug("Player entered proximity of music memory puzzle, activating puzzle %d", entity.id());
        //    // Reset puzzle state when player enters proximity
        //    enable_interactions(controller);
        //}

        if (controller.stage == controller.final_stage) {
            if (controller.max_spawn == controller.spawned_amount) {
                if (check_objectives(controller) == 0) {
                    // TO DO VISUAL SWAP
                    controller.is_completed = true;
                }
            } else {
                if (controller.spawn_timer < 0.f) {
                    controller.spawn_timer = controller.spawn_interval;
                    const int spawn_point = Randomizer::get_instance()->get_random_int(0, 4);
                    spawn_nearby(registry.transforms.get(entity).position + BLOCK_POSITIONS[spawn_point], controller);
                    controller.spawned_amount++;
                    logger.info("Ambush Spawn: %d of %d", controller.spawned_amount, controller.max_spawn);
                } else {
                    controller.spawn_timer -= dt;
                }
            }
        } else if (controller.stage == controller.final_stage - 1) {
            disable_interactions(controller);
            // TODO VISUAL SWAP
            controller.stage += 1;
        } else if (check_objectives(controller) > 0) {
            // TODO VISUAL SWAP
            disable_interactions(controller);
        } else if (controller.stage < controller.final_stage) {
            // TODO VISUAL SWAP
            enable_interactions(controller);
            for (const auto& block_entity : controller.children) {
                // Iterate each puzzle block to check for updates
                assert(registry.moon_puzzle_blocks.has(block_entity));
                auto& block = registry.moon_puzzle_blocks.get(block_entity);
                check_button(dt, entity, controller, block_entity, block);
            }
        }

        
        

    } else {
        controller.is_activated = false;
    }
}

Entity MoonPuzzleSystem::create_puzzle(vec2 puzzle_loc) {
    auto controller_entity = Entity();
    auto& controller = controllers->emplace(controller_entity, 0, PUZZLE_STAGES, AMBUSH_SPAWN_AMOUNT);

    auto& controller_transform = registry.transforms.emplace(controller_entity, position, 0.f, vec2(1.f));
    registry.proximities.insert(controller_entity, {PUZZLE_RADIUS * 2.f});
    registry.saveables.emplace(controller_entity);

    auto block_positions = BLOCK_POSITIONS;
    Randomizer::get_instance()->shuffle(block_positions);

    //// Construct the pillars
    for (size_t i = 0; i < BLOCK_POSITIONS.size(); i++) {
        auto block_entity = Entity();
        registry.moon_puzzle_blocks.emplace(block_entity, i+1);
        registry.transforms.emplace(block_entity, block_entity, controller_entity, block_positions[i], 0.f, vec2(1.f),
                                    controller_transform);
        registry.sprites.insert(block_entity,
                                SpriteHandler::create_sprite("ground/structure2", LayerType::OBJECTS,
                                Anchors::CENTER));
        registry.proximities.insert(block_entity, {TILE_SIZE * 2.f});
        registry.saveables.emplace(block_entity);
        controller.children.push_back(block_entity);
    }

    //// TODO Construct Indicators 

    return controller_entity;
}

void MoonPuzzleSystem::check_button(float dt, const Entity& controller_entity, MoonPuzzleController& controller, const Entity& button_entity,
                                    const MoonPuzzleBlock& button) {
    if (registry.interacteds.has(button_entity)) {
        // Remove the interacted (count as resolved)
        registry.interacteds.remove(button_entity);

        // TODO include activation effect function here
        logger.debug("Activated button %d", button.stage);
    
        if (button.stage == controller.stage + 1) {
            // TODO VISUAL EFFECT
            controller.stage = button.stage;
            logger.debug("Moving to stage %d of %d of puzzle", controller.stage, controller.final_stage);
        } else {
            // fail
            logger.debug("Player chose wrong answer. Spawning an enemy");
            spawn_nearby(registry.transforms.get(button_entity).position + registry.transforms.get(controller_entity).position, controller);
        }
    }
}

std::string MoonPuzzleSystem::get_system_name() {
    return "MoonPuzzleSystem";
}
