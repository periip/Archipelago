#include "music_memory_puzzle_system.hpp"

#include "core/ecs/components.hpp"
#include "render/anchors.hpp"
#include "render/sprite_handler.hpp"

void MusicMemoryPuzzleSystem::initialize(int a_priority) {
    logger = Logger("MusicMemoryPuzzleSystem", LoggerCategory::Puzzle);
    BasePuzzleSystem::initialize(a_priority, &registry.music_memory_controllers, &registry.music_memory_blocks);
}

void MusicMemoryPuzzleSystem::handle_controller(float dt, const Entity& entity, MusicMemoryController& controller) {
    if (registry.proximities.has(entity)) {
        if (!controller.is_activated) {
            // Reset puzzle state when player enters proximity
            controller.is_activated = true;
            controller.solve_state = 0;
            controller.play_sound_idx = 0;
            controller.play_sound_timer = PLAY_SOUND_COOLDOWN + PLAY_SOUND_INITIAL_DELAY;
            disable_interactions(controller);
        }

        handle_play_sound_sequence(dt, controller);
        for (const auto& block_entity : controller.children) {
            assert(registry.music_memory_blocks.has(block_entity));
            auto& block = registry.music_memory_blocks.get(block_entity);
            handle_puzzle_block(dt, controller, block_entity, block);
        }
    } else {
        controller.is_activated = false;
    }
}

Entity MusicMemoryPuzzleSystem::create_puzzle(const vec3& position) {
    auto controller_entity = Entity();
    auto controller = controllers->emplace(controller_entity, MEMORY_LENGTH);
    auto& transform = registry.transforms.emplace(controller_entity, position, 0.f, vec2(1.f));
    registry.proximities.insert(controller_entity, {100.f});

    for (int i = 0; i < MEMORY_LENGTH; i++) {
        auto block_entity = Entity();
        puzzle_blocks->emplace(block_entity, i);
        registry.transforms.emplace(block_entity, block_entity, controller_entity, BLOCK_POSITIONS[i], 0.f,
                                    vec2(1.f, 2.f), transform);
        registry.sprites.insert(block_entity,
                                SpriteHandler::create_sprite("rectangle", LayerType::OBJECTS, Anchors::CENTER));
        registry.aabbs.emplace(block_entity);
        controller.children.push_back(block_entity);
    }

    return controller_entity;
}

void MusicMemoryPuzzleSystem::handle_puzzle_block(float, MusicMemoryController& controller, const Entity& entity,
                                                  MusicMemoryBlock& puzzle_block) {
    if (puzzle_block.has_interacted) {
        puzzle_block.has_interacted = false;
        if (controller.correct_sequence[controller.solve_state] == puzzle_block.id) {
            controller.solve_state++;
            if (controller.solve_state == controller.correct_sequence.size()) {
                logger.info("Puzzle solved!");
                disable_interactions(controller);
            } else {
                enable_interactions(controller);
                controller.play_sound_timer = PLAY_SOUND_COOLDOWN;
                controller.play_sound_idx = 0;
            }
        } else {
            enable_interactions(controller);
            controller.play_sound_timer = PLAY_SOUND_COOLDOWN;
            controller.play_sound_idx = 0;
        }
    }
}

void MusicMemoryPuzzleSystem::handle_play_sound_sequence(float dt, MusicMemoryController& controller) {
    if (controller.play_sound_idx <= controller.solve_state) {
        if (controller.play_sound_timer <= 0.f) {
            controller.play_sound_timer = PLAY_SOUND_COOLDOWN;
            for (auto& child_entity : controller.children) {
                assert(registry.music_memory_blocks.has(child_entity));
                auto& block = registry.music_memory_blocks.get(child_entity);
                if (block.id == controller.correct_sequence[controller.play_sound_idx]) {
                    // TODO(Alex): play sound for this block
                    auto& parent_transform = registry.transforms.get(child_entity);

                    // TODO(Alex): spawn a musical note (right now it is a rectangle)
                    auto note_entity = Entity();
                    registry.transforms.emplace(note_entity, note_entity, child_entity, vec2(0.f, 0.f), 0.f, vec2(1.f),
                                                parent_transform);
                    registry.sprites.insert(note_entity, SpriteHandler::create_sprite(
                                                             "rectangle", LayerType::OBJECTS_HUD, Anchors::BOTTOM));
                    registry.tweens.insert(
                        note_entity,
                        Tween(true, {Keyframe(), Keyframe(750.f, vec2(0.f, 0.5f), 0.f, vec2(1.f)),
                                     Keyframe(100.f, vec2(0.f, 0.5f), 0.f, vec2(1.f), vec4(vec3(1.f), 0.f))}));
                }
            }
            controller.play_sound_idx++;
        } else {
            controller.play_sound_timer -= dt;
        }
    } else {
        if (!registry.interactables.has(controller.children.front())) {
            enable_interactions(controller);
        }
    }
}

std::string MusicMemoryPuzzleSystem::get_system_name() {
    return "MusicMemoryPuzzleSystem";
}
