#include "systems/world_system.hpp"

#include "core/common.hpp"
#include "core/ecs/registry.hpp"
#include "core/player.hpp"
#include "systems/cutscene_system.hpp"

Logger WorldSystem::logger("WorldSystem", LoggerCategory::System);
std::vector<BaseSystem*> WorldSystem::systems = {};

void WorldSystem::initialize(float a_physical_time, float a_scale) {
    Game::get_instance()->physical_time = a_physical_time;
    Game::get_instance()->time_scale = a_scale;

    logger.info("Successfully initialized WorldSystem");
}

void WorldSystem::step(float dt) {
    // Update the clock system with the time delta dt
    Game::get_instance()->physical_time += dt * Game::get_instance()->time_scale;

    const bool is_start_screen = Game::get_instance()->state == Game::State::START_SCREEN;

    for (auto system : systems) {
        if (!system->is_enabled()) {
            continue;
        }

        const bool is_start_screen_system =
            system->get_system_name() == "StartScreenSystem" || system->get_system_name() == "RenderSystem";

        if (is_start_screen) {
            // Only run start screen and render systems during start screen
            if (is_start_screen_system) {
                system->step(dt);
            }
        } else {
            // Run all non-pausing systems, plus pauseable systems during PLAYING or CUTSCENE
            if (!system->get_pauses() || Game::get_instance()->state == Game::State::PLAYING ||
                Game::get_instance()->state == Game::State::CUTSCENE) {
                system->step(dt);
            }
        }
    }
}

void WorldSystem::register_system(BaseSystem* system) {
    if (std::find(systems.begin(), systems.end(), system) != systems.end()) {
        logger.warn("System " + system->get_system_name() + " is already registered in WorldSystem");
        return;
    }

    // Use O(n) insertion to keep the systems sorted by priority (intentional
    // due to limited amount of systems)
    auto insert_position = std::upper_bound(
        systems.begin(), systems.end(), system,
        [](const BaseSystem* a, const BaseSystem* b) { return a->get_priority() > b->get_priority(); });
    systems.insert(insert_position, system);
}

float WorldSystem::get_physical_time() {
    return Game::get_instance()->physical_time;
}

float WorldSystem::get_time_scale() {
    return Game::get_instance()->time_scale;
}

void WorldSystem::start_new_game() {
    // Reset game state
    Game* game = Game::get_instance();
    game->world = WorldTime();
    game->physical_time = 0.f;
    game->time_scale = 1.f;
    game->tutorial_complete = false;
    game->axe_crafted = false;
    game->axe_attack_hints_spawned = false;
    game->hotbar_scroll_hint_dismissed = false;

    // Reset player
    g_player.reset();

    // Reset cutscene(just in case) and its finished flags
    CutsceneSystem::get_instance()->reset();
    for (auto& [name, def] : cutscene_definitions) {
        def.finished = false;
    }
    CutsceneSystem::get_instance()->play("intro");
    // intro cutscene sets game state as playing
    // game->state = Game::State::PLAYING;
}
