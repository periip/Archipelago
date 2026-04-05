#include "npc_system.hpp"

#include "core/ecs/cutscene_definitions.hpp"
#include "core/ecs/registry.hpp"
#include "core/logger.hpp"
#include "core/player.hpp"
#include "core/sound_engine.hpp"
#include "cutscene_system.hpp"
#include "notification_system.hpp"
#include "render/sprite_handler.hpp"
#include "tween/keyframes.hpp"

void NPCSystem::initialize(const int a_priority) {
    GameSystem::initialize(a_priority);
    logger = Logger("NPCSystem", LoggerCategory::System);
}

void NPCSystem::step(float /*dt*/) {
    // Disable interaction if the game is paused
    if (Game::get_instance()->state == Game::State::PAUSED) {
        return;
    }

    // after the end cutscene finishes, do the age-up/loot/fade
    if (waiting_for_final_cutscene && cutscene_definitions["end"].finished) {
        waiting_for_final_cutscene = false;

        g_player.age_up();
        g_player.add_items("PLAYERS_PIE", 1);
        NotificationSystem::get_instance()->create_notification("Mystical Pie");

        registry.npcs.for_each([&](const Entity& other_entity, const auto& other) {
            if (other.name == "Old Man") {
                registry.interactables.remove(other_entity);
                registry.colliders.remove(other_entity);
                registry.outlines.remove(other_entity);
                registry.tweens.emplace(other_entity, true, TweenKeyframes::fade_out(5000));
            }
        });
        return;
    }

    registry.npcs.for_each([&](const Entity& entity, const auto& npc) {
        if (!registry.interacteds.has(entity)) {
            return;
        }

        registry.interacteds.remove(entity);

        if (npc.name == "Final Chest") {
            auto& sprite = registry.sprites.get(entity);
            SpriteHandler::set_frame_of_sprite(sprite, 1, true);
            registry.interactables.remove(entity);
            registry.outlines.remove(entity);
            SoundEngine::get_instance()->play_sound_positional("interact/open_chest",
                                                               registry.transforms.get(entity).position, 50.f, 0.5f);

            CutsceneSystem::get_instance()->play("end");
            waiting_for_final_cutscene = true;
            return;
        }
    });
}

std::string NPCSystem::get_system_name() {
    return "NPCSystem";
}
