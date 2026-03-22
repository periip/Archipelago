#define SDL_MAIN_HANDLED

#if ARCHI_DEBUG
#define _CRTDBG_MAP_ALLOC  // NOLINT

#include <crtdbg.h>
#endif

#include <algorithm>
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

    WorldSystem::get_instance()->initialize(0.0f, 1.0f);
    PhysicsSystem::get_instance()->initialize(0);
    RenderSystem::get_instance()->initialize();

    load_item_definitions(config_path("items.json"));
    load_creature_definitions(config_path("creatures.json"));
    load_particle_definitions(config_path("particles.json"));
    load_note_definitions(config_path("notes.json"));
    load_cutscene_definitions(config_path("cutscenes/intro.json"));

    RenderSystem::get_instance()->ui_initialize();

    logger.trace("Trace shouldn't be printed with default logging level");

    DamageSystem::get_instance()->initialize(-1);
    /* ================= */
    SpawnPointGenerator::get_instance()->initialize();
    Map::get_instance()->initialize();

    TweenSystem::get_instance()->initialize();
    PlayerControlSystem::get_instance()->initialize(0);
    FootstepSystem::get_instance()->initialize(0);
    ProximitySystem::get_instance()->initialize(0);

    TimeSystem::get_instance()->initialize(0);
    VitalsSystem::get_instance()->initialize(0);
    NotificationSystem::get_instance()->initialize(0);
    MainPuzzleSystem::get_instance()->initialize(-2);
    DemoSystem::get_instance()->initialize(0);
    CreatureSystem::get_instance()->initialize(1);  // Decide the action before player
    HUDSystem::get_instance()->initialize(-1);
    CutsceneSystem::get_instance()->initialize(-50);
    AnimationSystem::get_instance()->initialize(-10);
    StartScreenSystem::get_instance()->initialize(50);
    ParticleSystem::get_instance()->initialize(-5);
    LootSystem::get_instance()->initialize(-2);
    RepairSystem::get_instance()->initialize(0);
    TileRepairSystem::get_instance()->initialize(0);
    NPCSystem::get_instance()->initialize(-1);
    /* ================ */
    /* Cleanup system must run last */
    CleanupSystem::get_instance()->initialize(-9999);

    auto sound_engine = SoundEngine::get_instance();
    sound_engine->initialize();
    // sound_engine->set_music_volume(0.02f);
    // sound_engine->play_music("main_theme");

    logger.info("All systems initialized, entering main loop");

    auto pt = std::chrono::steady_clock::now();  // monotonic timestamp from last frame
    auto* window = RenderSystem::get_instance()->get_window();

    // Clamp fps to a minimum of 10fps to prevent teleportation explots
    constexpr float MAX_DELTA_MS = 100.f;

    // Loop continues until the window is closed
    while (!glfwWindowShouldClose(window)) {
        // Poll for and process events (keyboard/mouse input, window resizing,
        // etc.)
        glfwPollEvents();

        const auto nt = std::chrono::steady_clock::now();
        float elapsed_ms =
            static_cast<float>((std::chrono::duration_cast<std::chrono::microseconds>(nt - pt)).count()) / 1000.f;
        pt = nt;

        const bool is_window_focused = glfwGetWindowAttrib(window, GLFW_FOCUSED) == GLFW_TRUE;
        const bool is_window_iconified = glfwGetWindowAttrib(window, GLFW_ICONIFIED) == GLFW_TRUE;

        if (!is_window_focused || is_window_iconified) {
            continue;
        }

        elapsed_ms = std::clamp(elapsed_ms, 0.f, MAX_DELTA_MS);

        WorldSystem::get_instance()->step(elapsed_ms);
    }

#if ARCHI_DEBUG
    // Source - https://stackoverflow.com/a/2153915
    // Posted by pankajt
    // Retrieved 2026-03-21, License - CC BY-SA 2.5

    // Send all reports to STDOUT
    _CrtSetReportMode(_CRT_WARN, _CRTDBG_MODE_FILE);
    _CrtSetReportFile(_CRT_WARN, _CRTDBG_FILE_STDOUT);
    _CrtSetReportMode(_CRT_ERROR, _CRTDBG_MODE_FILE);
    _CrtSetReportFile(_CRT_ERROR, _CRTDBG_FILE_STDOUT);
    _CrtSetReportMode(_CRT_ASSERT, _CRTDBG_MODE_FILE);
    _CrtSetReportFile(_CRT_ASSERT, _CRTDBG_FILE_STDOUT);

    _CrtDumpMemoryLeaks();
#endif

    return 0;
}
