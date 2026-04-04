#include "moon_puzzle_system.hpp"

#include "core/map.hpp"
#include "core/sound_engine.hpp"
#include "core/world_init.hpp"
#include "render/anchors.hpp"
#include "render/sprite_handler.hpp"
#include "render/utilities.hpp"
#include "systems/cleanup_system.hpp"
#include "systems/creatures/creatures_system.hpp"
#include "systems/physics/physics_system.hpp"

MoonPuzzleSystem::MoonPuzzleSystem() {
    initialize(0);
}

void MoonPuzzleSystem::initialize(int a_priority) {
    BasePuzzleSystem::initialize(a_priority, &registry.moon_puzzle_controllers);
    logger = Logger("MoonPuzzleSystem", LoggerCategory::Puzzle);
}

void MoonPuzzleSystem::spawn_nearby(vec2 loc, MoonPuzzleController& controller) {
    const CreatureType ct =
        SPAWN_POOL[Randomizer::get_instance()->get_random_int(0, static_cast<int>(SPAWN_POOL.size()) - 1)];
    const CreatureDefinition& def = creature_definitions[ct];

    const Entity verify_entity = Entity();
    Transform& t = registry.transforms.emplace(verify_entity, loc, 0.f, vec2(1.f));
    const auto& col =
        def.mesh_bounds.size()
            ? registry.colliders.insert(
                  verify_entity,
                  Collider{PhysicsSystem::generate_aabb_from_mesh(def.mesh_bounds.at(CollisionType::ATTACK)), {}})
            : registry.colliders.insert(verify_entity, Collider{def.aabb, {}});
    logger.debug("Collider mesh size: %d", col.mesh_bounds.size());

    const vec2 start_position = t.position;
    for (int attempt = 0; attempt < 20; ++attempt) {
        if (!Map::get_instance()->is_collidable(col.box, t.position) &&
            !PhysicsSystem::get_instance()->check_collisions(verify_entity, t)) {
            const Entity& creature = CreatureSystem::get_instance()->spawn_creature(t.position, ct);
            registry.objective_targets.emplace(creature, controller.controller_id);
            CleanupSystem::get_instance()->to_remove.emplace(verify_entity);
            return;
        }
        const float angle = Randomizer::get_random_float(0.f, 2 * M_PI);
        const float distance = Randomizer::get_random_float(1.0f, 32.f);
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

void MoonPuzzleSystem::update_sprites(bool alternate, MoonPuzzleController& controller) {
    if (controller.alt_state != alternate) {
        controller.alt_state = alternate;

        for (const Entity& indicator_entity : controller.indicators) {
            Sprite& moon_sp = registry.sprites.get(indicator_entity);
            if (alternate) {
                SpriteHandler::shift_img_loc_of_sprite(moon_sp, 0, 1);
            } else {
                SpriteHandler::shift_img_loc_of_sprite(moon_sp, 0, -1);
            }
        }

        for (const Entity& block_entity : controller.children) {
            Sprite& block_sp = registry.sprites.get(block_entity);
            const int channel_offset = (alternate) ? -1 : 1;
            SpriteHandler::shift_img_loc_of_sprite(block_sp, channel_offset, 0);
        }
    }
}

void MoonPuzzleSystem::handle_controller(float dt, const Entity& entity, MoonPuzzleController& controller) {
    if (registry.finished_puzzles.has(entity)) {
        return;
    }

    if (registry.nearbys.has(entity)) {
        if (controller.stage == controller.final_stage) {
            if (controller.max_spawn == controller.spawned_amount) {
                if (check_objectives(controller) == 0) {
                    update_sprites(false, controller);
                    registry.finished_puzzles.emplace(entity);

                    auto note_entity = create_ground_item(
                        "NOTE", registry.transforms.get(entity).position + vec2(0.f, -32.f), "note", 1, NOTE_SCALE);
                    registry.note_items.insert(note_entity, {"MOON_PUZZLE"});
                    create_ground_item("GLOWING_DUST", registry.transforms.get(entity).position + vec2(8.f, 8.f),
                                       "glowing_dust", 1, 1.5f);
                    create_ground_item("CLOVER_LEAF", registry.transforms.get(entity).position + vec2(10.f, 10.f),
                                       "clover_leaf", 1, 1.5f);
                    SoundEngine::get_instance()->stop_music();
                    SoundEngine::get_instance()->play_sound("world/moon_puzzle_complete", 1.f);
                }
            } else {
                if (!ambush_music_initialized) {
                    SoundEngine::get_instance()->crossfade_music("moon_ambush", 1000);
                    SoundEngine::get_instance()->set_music_volume(0.25f);
                    ambush_music_initialized = true;
                }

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
            update_sprites(true, controller);
            disable_interactions(controller);
            controller.stage += 1;
        } else if (check_objectives(controller) > 0) {
            update_sprites(true, controller);
            disable_interactions(controller);
        } else if (controller.stage < controller.final_stage) {
            update_sprites(false, controller);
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

Entity MoonPuzzleSystem::create_puzzle(const vec2& position) {
    auto controller_entity = Entity();
    auto& controller = controllers->emplace(controller_entity, 1, PUZZLE_STAGES, AMBUSH_SPAWN_AMOUNT, SPAWN_RATE);

    auto& controller_transform = registry.transforms.emplace(controller_entity, position, 0.f, vec2(1.f));
    registry.proximities.insert(controller_entity, {PUZZLE_RADIUS * 2.f});
    registry.saveables.emplace(controller_entity);

    auto block_positions = BLOCK_POSITIONS;
    Randomizer::get_instance()->shuffle(block_positions);

    //// Construct the pillars
    for (size_t i = 0; i < BLOCK_POSITIONS.size(); i++) {
        auto block_entity = Entity();
        registry.moon_puzzle_blocks.emplace(block_entity, i + 1);
        registry.transforms.emplace(block_entity, block_entity, controller_entity, block_positions[i], 0.f, vec2(1.5f),
                                    controller_transform);
        Sprite& block_sprite = registry.sprites.insert(
            block_entity,
            SpriteHandler::create_sprite("structures/moon_puzzle_block", LayerType::GROUND_OBJECTS, Anchors::CENTER));
        SpriteHandler::set_frame_of_sprite(block_sprite, static_cast<int>(i));
        registry.proximities.insert(block_entity, {TILE_SIZE * 2.f});
        registry.saveables.emplace(block_entity);

        registry.colliders.insert(block_entity, {{1.5f, 1.5f, 3.f, 3.f}, {}});
        controller.children.push_back(block_entity);
    }

    const Entity indicator_entity = Entity();
    controller.indicators.push_back(indicator_entity);
    registry.transforms.emplace(indicator_entity, indicator_entity, controller_entity, vec2(0.f), 0.f, vec2(3.f),
                                controller_transform);
    registry.sprites.insert(indicator_entity, SpriteHandler::create_sprite("structures/moon_puzzle_center",
                                                                           LayerType::GROUND_OBJECTS, Anchors::CENTER));
    registry.saveables.emplace(indicator_entity);

    return controller_entity;
}

void MoonPuzzleSystem::check_button(float /*dt*/, const Entity& controller_entity, MoonPuzzleController& controller,
                                    const Entity& button_entity, const MoonPuzzleBlock& button) {
    if (registry.interacteds.has(button_entity)) {
        registry.interacteds.remove(button_entity);
        disable_interactions(controller);

        // TODO(Leave)(Blake) include activation effect function here
        logger.debug("Activated button %d", button.stage);

        const mat3& model_matrix = to_optimized_model_matrix(registry.transforms.get(button_entity));
        const vec2& pos = model_matrix[2];
        SoundEngine::get_instance()->play_sound_positional("world/moon_puzzle/button", pos, 100.f, 0.75f);

        if (button.stage == controller.stage + 1) {
            controller.stage = button.stage;
            logger.debug("Moving to stage %d of %d of puzzle", controller.stage, controller.final_stage);
            for (const Entity& indicator_entity : controller.indicators) {
                const mat3& model_matrix = to_optimized_model_matrix(registry.transforms.get(indicator_entity));
                const vec2& pos = model_matrix[2];
                SoundEngine::get_instance()->play_sound_positional("world/moon_puzzle/progress", pos, 100.f, 1.f);
                Sprite& moon_sp = registry.sprites.get(indicator_entity);
                SpriteHandler::shift_img_loc_of_sprite(moon_sp, 1, 0);
            }

        } else {
            logger.debug("Player chose wrong answer. Spawning an enemy");
            SoundEngine::get_instance()->play_sound("world/moon_puzzle/wrong", 0.3f);
            spawn_nearby(
                registry.transforms.get(button_entity).position + registry.transforms.get(controller_entity).position,
                controller);
        }
    }
}

void MoonPuzzleSystem::reset(const Entity& entity, MoonPuzzleController& controller) {
    for (const auto& block_entity : controller.children) {
        registry.remove_all_components_of(block_entity);
    }
    for (const auto& indicator_entity : controller.indicators) {
        registry.remove_all_components_of(indicator_entity);
    }
    registry.remove_all_components_of(entity);
    ambush_music_initialized = false;
}

std::string MoonPuzzleSystem::get_system_name() {
    return "MoonPuzzleSystem";
}
