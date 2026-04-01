#define SDL_MAIN_HANDLED

#if ARCHI_DEBUG && defined(_WIN32)
#define _CRTDBG_MAP_ALLOC  // NOLINT

#include <crtdbg.h>
#endif

#include <chrono>

#include "core/ecs/creature_definitions.hpp"
#include "core/ecs/cutscene_definitions.hpp"
#include "core/ecs/ecs.hpp"
#include "core/ecs/item_definitions.hpp"
#include "core/ecs/particle_definitions.hpp"
#include "core/logger.hpp"
#include "core/map.hpp"
#include "core/sound_engine.hpp"
#include "core/spawn_point_generator.hpp"
#include "core/utilities.hpp"
#include "systems/hud_system.hpp"
#include "systems/start_screen_system.hpp"
#include "systems/systems.hpp"

int main() {
    // Enable memory leak detection in debug mode on Windows
#if ARCHI_DEBUG && defined(_WIN32)
    _CrtSetDbgFlag(_CRTDBG_ALLOC_MEM_DF | _CRTDBG_LEAK_CHECK_DF);
#endif

    // Set the active logger categories
    Logger::set_active_categories(LoggerCategory::All);
    Logger::set_active_logger_level(LoggerLevel::Warn);

    Logger logger("Main", LoggerCategory::Core);
    logger.info("Logger initialized");

    Config core_config(config_path("core.json"));

    WorldSystem::get_instance()->initialize(0.0f, 1.0f);
    PhysicsSystem::get_instance()->initialize(core_config.get<int>("priorities", "physics"));

    auto* render_system = RenderSystem::get_instance();
    render_system->initialize(core_config.get<int>("priorities", "render"));

    load_item_definitions(config_path("items.json"));
    load_creature_definitions(config_path("creatures.json"));
    load_particle_definitions(config_path("particles.json"));
    load_note_definitions(config_path("notes.json"));
    load_repair_reqs(config_path("repair_reqs.json"));
    load_cutscene_definitions(config_path("cutscenes/intro.json"));

    render_system->ui_initialize();
    render_system->set_pauses(false);
    auto* window = render_system->get_window();
    GLFWimage icon{};
    std::vector<stbi_uc> icon_pixels;
    const auto icon_path = texture_path("icon.png");
    if (render_system->load_image(icon_path, icon, icon_pixels)) {
        glfwSetWindowIcon(window, 1, &icon);
    } else {
        logger.warn("Failed to load window icon from path %s", icon_path.c_str());
    }

    logger.trace("Trace shouldn't be printed with default logging level");

    DamageSystem::get_instance()->initialize(core_config.get<int>("priorities", "damage"));
    /* ================= */
    SpawnPointGenerator::get_instance()->initialize();
    Map::get_instance()->initialize();

    TweenSystem::get_instance()->initialize(core_config.get<int>("priorities", "tween"));
    PlayerControlSystem::get_instance()->initialize(core_config.get<int>("priorities", "player_control"));
    FootstepSystem::get_instance()->initialize(core_config.get<int>("priorities", "footstep"));
    ProximitySystem::get_instance()->initialize(core_config.get<int>("priorities", "proximity"));

    TimeSystem::get_instance()->initialize(core_config.get<int>("priorities", "time"));
    VitalsSystem::get_instance()->initialize(core_config.get<int>("priorities", "vitals"));
    NotificationSystem::get_instance()->initialize(core_config.get<int>("priorities", "notification"));
    MainPuzzleSystem::get_instance()->initialize(core_config.get<int>("priorities", "main_puzzle"));
    DemoSystem::get_instance()->initialize(core_config.get<int>("priorities", "demo"));
    CreatureSystem::get_instance()->initialize(core_config.get<int>("priorities", "creature"));
    HUDSystem::get_instance()->initialize(core_config.get<int>("priorities", "hud"));

    CutsceneSystem::get_instance()->initialize(core_config.get<int>("priorities", "cutscene"));
    CutsceneSystem::get_instance()->set_pauses(false);

    AnimationSystem::get_instance()->initialize(core_config.get<int>("priorities", "animation"));
    AnimationSystem::get_instance()->set_pauses(false);

    StartScreenSystem::get_instance()->initialize(core_config.get<int>("priorities", "start_screen"));
    StartScreenSystem::get_instance()->set_pauses(false);

    ParticleSystem::get_instance()->initialize(core_config.get<int>("priorities", "particle"));
    ParticleSystem::get_instance()->set_pauses(false);

    LootSystem::get_instance()->initialize(core_config.get<int>("priorities", "loot"));
    RepairSystem::get_instance()->initialize(core_config.get<int>("priorities", "repair"));
    TileRepairSystem::get_instance()->initialize(core_config.get<int>("priorities", "tile_repair"));
    NPCSystem::get_instance()->initialize(core_config.get<int>("priorities", "npc"));
    /* ================ */
    /* Cleanup system must run last */
    CleanupSystem::get_instance()->initialize(core_config.get<int>("priorities", "cleanup"));
    CleanupSystem::get_instance()->set_pauses(false);

    auto sound_engine = SoundEngine::get_instance();
    sound_engine->initialize();
    // sound_engine->set_music_volume(0.02f);
    // sound_engine->play_music("main_theme");

    logger.info("All systems initialized, entering main loop");

    auto pt = std::chrono::steady_clock::now();  // monotonic timestamp from last frame

    // Clamp fps to a minimum of 10fps to prevent teleportation explots
    constexpr float MAX_DELTA_MS = 100.f;

#if defined(__linux__)
    const bool skip_focus_gate = glfwGetPlatform() == GLFW_PLATFORM_WAYLAND;
    if (skip_focus_gate) {
        logger.info("Wayland detected, skipping focus gate in main loop");
    }
#else
    constexpr bool skip_focus_gate = false;
#endif

    // Loop continues until the window is closed
    int consecutive_lag_frame = 0;
    while (!glfwWindowShouldClose(window)) {
        // Poll for and process events (keyboard/mouse input, window resizing,
        // etc.)
        glfwPollEvents();

        const auto nt = std::chrono::steady_clock::now();
        float elapsed_ms =
            static_cast<float>((std::chrono::duration_cast<std::chrono::microseconds>(nt - pt)).count()) / 1000.f;
        pt = nt;

        if (!skip_focus_gate) {
            const bool is_window_focused = glfwGetWindowAttrib(window, GLFW_FOCUSED) == GLFW_TRUE;
            const bool is_window_iconified = glfwGetWindowAttrib(window, GLFW_ICONIFIED) == GLFW_TRUE;

            if (!is_window_focused || is_window_iconified) {
                continue;
            }
        }

        elapsed_ms = std::clamp(elapsed_ms, 0.f, MAX_DELTA_MS);
#ifndef NDEBUG
        const float frame_time_30_fps = 1000.f / 30.f;
        if (elapsed_ms > frame_time_30_fps && consecutive_lag_frame < 5) {
            logger.warn("Last frame computed with less than 30 fps (last frame time was %f, expected less than %f)",
                        elapsed_ms, frame_time_30_fps);
            consecutive_lag_frame++;
            if (consecutive_lag_frame == 5) {
                logger.error("The game continues to lag, give up on logging lag frames for now");
            }
        } else if (elapsed_ms < frame_time_30_fps) {
            consecutive_lag_frame = 0;
        }
#endif

        WorldSystem::get_instance()->step(elapsed_ms);
    }
    return 0;
}
