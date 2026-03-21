#include "npc_system.hpp"

#include "core/ecs/registry.hpp"
#include "core/logger.hpp"
#include "core/player.hpp"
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

    registry.npcs.for_each([&](const Entity& entity, const auto& npc) {
        if (!registry.interacteds.has(entity)) {
            return;
        }

        if (npc.name == "Old Man") {
            RenderSystem::get_instance()->get_ui().get_old_man_screen().show();
            Game::get_instance()->state = Game::State::PAUSED;
        } else if (npc.name == "Final Chest") {
            auto& sprite = registry.sprites.get(entity);
            SpriteHandler::set_frame_of_sprite(sprite, 1, true);
            registry.interactables.remove(entity);
            g_player.age_up();

            registry.npcs.for_each([&](const Entity& other_entity, const auto& other) {
                if (other.name == "Old Man") {
                    registry.tweens.emplace(other_entity, true, TweenKeyframes::fade_out(5000));
                }
            });
        }

        registry.interacteds.remove(entity);
    });
}

std::string NPCSystem::get_system_name() {
    return "NPCSystem";
}
