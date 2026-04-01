#include "music_memory_puzzle_system.hpp"

#include "core/common.hpp"
#include "core/ecs/components.hpp"
#include "core/ecs/registry.hpp"
#include "core/player.hpp"
#include "core/randomizer.hpp"
#include "core/sound_engine.hpp"
#include "core/world_init.hpp"
#include "render/anchors.hpp"
#include "render/animation_state_handler.hpp"
#include "render/sprite_handler.hpp"
#include "tween/keyframes.hpp"

MusicMemoryPuzzleSystem::MusicMemoryPuzzleSystem() {
    initialize(0);
}

void MusicMemoryPuzzleSystem::initialize(int a_priority) {
    BasePuzzleSystem::initialize(a_priority, &registry.music_memory_controllers);
    logger = Logger("MusicMemoryPuzzleSystem", LoggerCategory::Puzzle);
}

void MusicMemoryPuzzleSystem::handle_controller(float dt, const Entity& entity, MusicMemoryController& controller) {
    if (registry.finished_puzzles.has(entity)) {
        return;
    }

    if (registry.nearbys.has(entity)) {
        if (!controller.is_activated) {
            logger.debug("Player entered proximity of music memory puzzle, activating puzzle %d", entity.id());
            // Reset puzzle state when player enters proximity
            controller.is_activated = true;
            controller.solve_state = 0;

            reset_sequence(controller);

            controller.play_sound_idx = 0;
            controller.play_sound_timer = PLAY_SOUND_COOLDOWN + PLAY_SOUND_INITIAL_DELAY;
            disable_interactions(controller);
        }

        // Play the sound sequence (if needed)
        handle_play_sound_sequence(dt, controller);
        for (const auto& block_entity : controller.children) {
            // Iterate each puzzle block to check for updates
            assert(registry.music_memory_blocks.has(block_entity));
            auto& block = registry.music_memory_blocks.get(block_entity);
            handle_puzzle_block(dt, entity, controller, block_entity, block);
        }
    } else {
        controller.is_activated = false;
    }
}

Entity MusicMemoryPuzzleSystem::create_puzzle(const vec2& position) {
    // Construct the controller
    auto controller_entity = Entity();
    auto& controller = controllers->emplace(controller_entity, MEMORY_LENGTH);
    reset_sequence(controller);

    auto& transform = registry.transforms.emplace(controller_entity, position, 0.f, vec2(1.f));
    // Add proximity to allow triggering only within a certain distance
    registry.proximities.insert(controller_entity, {PUZZLE_RADIUS * 2.f});
    registry.saveables.emplace(controller_entity);
    auto block_positions = BLOCK_POSITIONS;
    Randomizer::get_instance()->shuffle(block_positions);

    // Create a progress altar
    const auto altar_entity = Entity();
    registry.transforms.emplace(altar_entity, altar_entity, controller_entity, vec2(0.f, 0.f), 0.f, vec2(2.f),
                                transform);
    registry.sprites.insert(altar_entity,
                            SpriteHandler::create_sprite("structures/altar", LayerType::OBJECTS, Anchors::CENTER));
    auto& altar_collider = registry.colliders.emplace(altar_entity);
    altar_collider.box = AABB(6.f, 8.f, 7.f, 7.f);
    registry.debug_meshes.emplace(altar_entity);
    registry.music_memory_blocks.emplace(altar_entity, -1);
    registry.saveables.emplace(altar_entity);
    controller.children.push_back(altar_entity);

    // Construct the pillars
    for (size_t i = 0; i < BLOCK_POSITIONS.size(); i++) {
        auto block_entity = Entity();
        registry.music_memory_blocks.emplace(block_entity, i);

        // Passing a reference to parent transform crashed the program after I added more transforms elsewhere,
        // reallocation might've invalidated it.
        auto& block_transform = registry.transforms.emplace(block_entity, block_positions[i], 0.f, vec2(1.f));
        block_transform.parent = controller_entity;
        registry.transforms.get(controller_entity).children.push_back(block_entity);
        registry.sprites.insert(
            block_entity, SpriteHandler::create_sprite("structures/structure2", LayerType::OBJECTS, Anchors::CENTER));
        auto& collider = registry.colliders.emplace(block_entity);
        collider.box = AABB(0.f, 12.f);
        registry.proximities.insert(block_entity, {TILE_SIZE});
        registry.saveables.emplace(block_entity);
        controller.children.push_back(block_entity);
    }

    return controller_entity;
}

void MusicMemoryPuzzleSystem::handle_puzzle_block(float, const Entity& controller_entity,
                                                  MusicMemoryController& controller, const Entity& entity,
                                                  MusicMemoryBlock& puzzle_block) {
    if (registry.interacteds.has(entity)) {
        // Disable interactions
        registry.interacteds.remove(entity);
        trigger_puzzle_block(entity, puzzle_block);

        logger.debug("Player interacted with block %d of puzzle %d", puzzle_block.id, entity.id());
        if (controller.correct_sequence[controller.solve_state] == puzzle_block.id) {
            controller.solve_state++;
            if (controller.solve_state == controller.solve_stage) {
                logger.info("Player cleared stage %d in music memory puzzle", controller.solve_stage);
                controller.solve_stage++;
                controller.solve_state = 0;
                sync_altar_progress(controller);
                reset_sequence(controller);
                disable_interactions(controller);

                auto effect_entity = Entity();
                const auto& controller_transform = registry.transforms.get(controller_entity);
                registry.transforms.emplace(effect_entity, controller_transform.position, 0.f,
                                            controller_transform.scale * 2.f);
                auto& effect_sprite = registry.sprites.insert(
                    effect_entity, SpriteHandler::create_sprite("effects/altar_success", LayerType::OBJECTS_HUD));
                registry.tweens.emplace(effect_entity, true,
                                        TweenKeyframes::float_pos(500.f, vec2(0.f, TILE_SIZE / 2.f)));

                auto& animate = registry.animates.emplace(effect_entity);
                AnimationStateHandler::add_animate_item(animate, effect_sprite, false, 100.f, false);
                if (static_cast<size_t>(controller.solve_stage) > controller.correct_sequence.size()) {
                    logger.info("Player solved the music memory puzzle");
                    registry.finished_puzzles.emplace(controller_entity);

                    SoundEngine::get_instance()->play_sound("bubbles_bursting", 1.f);
                    // increase the item slot to the max
                    g_player.set_num_hotbar_slots(GlobalPlayer::MAX_HOTBAR_SLOTS);
                    // spawn notes after the player finished the puzzle near the center of the puzzle
                    const Entity music_puzzle_note_entity =
                        create_ground_item("NOTE", vec2(2025, 3988), "note", 1, NOTE_SCALE);
                    registry.note_items.insert(music_puzzle_note_entity, {"MUSIC PUZZLE NOTE"});
                    create_ground_item("REPAIR_HAMMER", vec2(2025, 3988), "repair_hammer", 1, 1.f);
                    create_ground_item("SEASHELL", vec2(2010, 3988), "seashell", 1, SEASHELL_SCALE);
                    registry.note_items.insert(music_puzzle_note_entity, {"MUSIC_PUZZLE"});
                    const Entity bridge_note_entity =
                        create_ground_item("NOTE", vec2(2540, 3635), "note", 1, NOTE_SCALE);
                    registry.note_items.insert(bridge_note_entity, {"BRIDGE_NOTE"});
                    create_ground_item("WATERMELON", vec2(2025, 3990), "watermelon", 1, 1.f);
                } else {
                    // Play sound sequence for current stage
                    controller.play_sound_timer = PLAY_SOUND_COOLDOWN;
                    controller.play_sound_idx = 0;
                }
            }
        } else {
            // Wrong block, reset the solve state (not the stage)
            logger.info("Expected %d, %d found", controller.correct_sequence[controller.solve_state], puzzle_block.id);
            disable_interactions(controller);
            controller.solve_state = 0;
            controller.play_sound_timer = PLAY_SOUND_COOLDOWN;
            controller.play_sound_idx = 0;
            auto effect_entity = Entity();
            const auto& controller_transform = registry.transforms.get(controller_entity);
            registry.transforms.emplace(effect_entity, controller_transform.position, 0.f,
                                        controller_transform.scale * 2.f);
            auto& effect_sprite = registry.sprites.insert(
                effect_entity, SpriteHandler::create_sprite("effects/altar_failed", LayerType::OBJECTS_HUD));
            registry.tweens.emplace(effect_entity, true, TweenKeyframes::float_pos(500.f, vec2(0.f, -TILE_SIZE / 2.f)));

            auto& animate = registry.animates.emplace(effect_entity);
            AnimationStateHandler::add_animate_item(animate, effect_sprite, false, 100.f, false);
        }
    }
}

void MusicMemoryPuzzleSystem::handle_play_sound_sequence(float dt, MusicMemoryController& controller) {
    if (controller.play_sound_idx < controller.solve_stage) {
        if (controller.play_sound_timer <= 0.f) {
            controller.play_sound_timer += PLAY_SOUND_COOLDOWN;
            // Trigger the correct block to showcase the sound to player
            for (auto& child_entity : controller.children) {
                assert(registry.music_memory_blocks.has(child_entity));
                auto& block = registry.music_memory_blocks.get(child_entity);
                if (block.id == controller.correct_sequence[controller.play_sound_idx]) {
                    trigger_puzzle_block(child_entity, block);
                    break;
                }
            }
            controller.play_sound_idx++;
        } else {
            controller.play_sound_timer -= dt;
        }
    } else {
        if (controller.solve_state == 0) {
            enable_interactions(controller);
        }
    }
}

void MusicMemoryPuzzleSystem::trigger_puzzle_block(const Entity& entity, const MusicMemoryBlock& block) {
    auto& parent_transform = registry.transforms.get(entity);

    auto note_entity = Entity();
    registry.transforms.emplace(note_entity, note_entity, entity, vec2(0.f, 4.f), 0.f, vec2(0.5), parent_transform);
    registry.sprites.insert(note_entity,
                            SpriteHandler::create_sprite("ui/musical_note", LayerType::OBJECTS_HUD, Anchors::BOTTOM));
    // Add some tweening effect to the note
    registry.tweens.insert(
        note_entity, Tween(true, {Keyframe(0.f, vec2(0.f, 0.f), 0.f, vec2(1.f), vec4(BLOCK_COLORS[block.id], 1.f)),
                                  Keyframe(750.f, vec2(0.f, 2.f), 0.f, vec2(1.f), vec4(BLOCK_COLORS[block.id], 1.f)),
                                  Keyframe(100.f, vec2(0.f, 2.f), 0.f, vec2(1.f), vec4(BLOCK_COLORS[block.id], 0.f))}));
    // Add sound effect
    SoundEngine::get_instance()->play_sound(format("harpo/%d", block.id), 1.f);
}

void MusicMemoryPuzzleSystem::reset_sequence(MusicMemoryController& controller) {
    for (auto& element : controller.correct_sequence) {
        element = Randomizer::get_instance()->get_random_int(0, static_cast<int>(BLOCK_POSITIONS.size()) - 1);
    }
}

void MusicMemoryPuzzleSystem::sync_altar_progress(const MusicMemoryController& controller) {
    for (auto& child_entity : controller.children) {
        assert(registry.music_memory_blocks.has(child_entity));
        auto& block = registry.music_memory_blocks.get(child_entity);
        if (block.id == -1) {
            auto& sprite = registry.sprites.get(child_entity);
            SpriteHandler::set_frame_of_sprite(sprite, controller.solve_stage - 1);
            break;
        }
    }
}

std::string MusicMemoryPuzzleSystem::get_system_name() {
    return "MusicMemoryPuzzleSystem";
}

bool MusicMemoryPuzzleSystem::is_puzzle_completed() {
    bool completed = false;
    for (const auto& controller_entity : controllers->entities) {
        if (registry.finished_puzzles.has(controller_entity)) {
            completed = true;
            break;
        }
    }
    return completed;
}

void MusicMemoryPuzzleSystem::reset(const Entity& entity, MusicMemoryController& controller) {
    for (const auto& block_entity : controller.children) {
        registry.remove_all_components_of(block_entity);
    }
    registry.remove_all_components_of(entity);
}
