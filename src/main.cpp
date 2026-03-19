#include "systems/animation_system.hpp"
#define SDL_MAIN_HANDLED
#include <chrono>

#include "core/common.hpp"
#include "core/config.hpp"
#include "core/ecs/creature_definitions.hpp"
#include "core/ecs/cutscene_definitions.hpp"
#include "core/ecs/ecs.hpp"
#include "core/ecs/item_definitions.hpp"
#include "core/ecs/particle_definitions.hpp"
#include "core/ecs/registry.hpp"
#include "core/logger.hpp"
#include "core/map.hpp"
#include "core/sound_engine.hpp"
#include "core/spawn_point_generator.hpp"
#include "core/utilities.hpp"
#include "systems/hud_system.hpp"
#include "systems/start_screen_system.hpp"
#include "systems/systems.hpp"

int main() {
    // Set the active logger categories
    Logger::set_active_categories(LoggerCategory::All);

    Logger logger("Main", LoggerCategory::Core);
    logger.info("Logger initialized");

    load_item_definitions(config_path("items.json"));
    load_creature_definitions(config_path("creatures.json"));
    load_particle_definitions(config_path("particles.json"));
    load_note_definitions(config_path("notes.json"));
    load_cutscene_definitions(config_path("cutscenes/intro.json"));

    logger.trace("Trace shouldn't be printed with default logging level");

    logger.info("Hello %d", registry.items.size());

    Config config(config_path("core.json"));
    logger.info(config.to_json().dump(4));
    logger.info("Version: %s", config.get<std::string>("version"));
    logger.info("test.value1: %d", config.get<int>("test", "value1"));
    logger.info("No key: " + config.get_optional<std::string>("nokey").value_or("default"));

    WorldSystem::get_instance()->initialize(0.0f, 1.0f);
    RenderSystem::get_instance()->initialize();
    PhysicsSystem::get_instance()->initialize(0);
    /* Collision Systems */
    /* Must run after PhysicsSystem */
    DamageSystem::get_instance()->initialize(-1);
    /* ================= */
    SpawnPointGenerator::get_instance()->initialize();
    Map::get_instance()->initialize();

    TweenSystem::get_instance()->initialize();
    PlayerControlSystem::get_instance()->initialize(0);
    FootstepSystem::get_instance()->initialize(0);
    ProximitySystem::get_instance()->initialize(0);

    TimeSystem::get_instance()->initialize(0);
    NotificationSystem::get_instance()->initialize(0);
    MainPuzzleSystem::get_instance()->initialize(-2);
    DemoSystem::get_instance()->initialize(0);
    CreatureSystem::get_instance()->initialize(0);
    HUDSystem::get_instance()->initialize(-1);
    CutsceneSystem::get_instance()->initialize(-50);
    AnimationSystem::get_instance()->initialize(-10);
    StartScreenSystem::get_instance()->initialize(50);
    ParticleSystem::get_instance()->initialize(-5);
    LootSystem::get_instance()->initialize(-2);
    /* ================ */
    /* Cleanup system must run last */
    CleanupSystem::get_instance()->initialize(-9999);

    auto sound_engine = SoundEngine::get_instance();
    sound_engine->initialize();
    // sound_engine->set_music_volume(0.02f);
    // sound_engine->play_music("main_theme");

    logger.info("All systems initialized, entering main loop");
    // intro cutscene sets game state as playing
    CutsceneSystem::get_instance()->play("intro");

    auto pt = std::chrono::high_resolution_clock::now();  // the timestamp from
                                                          // the last frame
    // Loop continues until the window is closed
    while (!glfwWindowShouldClose(RenderSystem::get_instance()->get_window())) {
        // Poll for and process events (keyboard/mouse input, window resizing,
        // etc.)
        glfwPollEvents();

        auto nt = std::chrono::high_resolution_clock::now();  // current frame
                                                              // timestamp
        const float elapsed_ms =
            static_cast<float>((std::chrono::duration_cast<std::chrono::microseconds>(nt - pt)).count()) / 1000.f;
        // logger.info("Elapsed time: " + std::to_string(elapsed_ms));
        // const float capped_dt = std::min(elapsed_ms, 50.f);  // cap at 50ms max
        WorldSystem::get_instance()->step(elapsed_ms);
        pt = nt;
    }

    return 0;
}
