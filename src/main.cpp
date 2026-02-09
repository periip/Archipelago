#include <chrono>
#include <iostream>

#include "core/common.hpp"
#include "core/config.hpp"
#include "core/ecs/ecs.hpp"
#include "core/ecs/registry.hpp"
#include "core/format.hpp"
#include "core/image.hpp"
#include "core/logger.hpp"
#include "core/map.hpp"
#include "core/player.hpp"
#include "systems/systems.hpp"

int main() {
    // Set the active logger categories
    Logger::set_active_categories(LoggerCategory::All);

    Logger logger("Main", LoggerCategory::Core);
    logger.info("Logger initialized");
    logger.trace("Trace shouldn't be printed with default logging level");

    logger.info("Hello " + std::to_string(registry.items.size()));

    Config config(config_path("core.json"));
    logger.info(config.to_json().dump(4));
    logger.info("Version: " + config.get<std::string>("version"));
    logger.info(format("test.value1: %d", config.get<int>("test", "value1")));
    logger.info("No key: " +
                config.get_optional<std::string>("nokey").value_or("default"));

    Image error(texture_path("island_simple.png"));
    logger.info("Checking pixel value at (265, 483): " +
                glm::to_string(error.get_pixel(265, 483)));

    WorldSystem::get_instance()->initialize(0.0f, 1.0f);
    RenderSystem::get_instance()->initialize();
    TweenSystem::get_instance()->initialize();
    PlayerControlSystem::get_instance()->initialize(0);
    ProximitySystem::get_instance()->initialize(0);
    DemoSystem::get_instance()->initialize(0);
    PhysicsSystem::get_instance()->initialize(0);
    PhysSystem::get_instance()->initialize(2, 100.0f, vec2(1000.0f, 1100.0f));
    CollisionSystem::get_instance()->initialize(3);
    CollisionResolveSystem::get_instance()->initialize(4, 0.1);
    PlayerControlSystem::get_instance()->initialize(0);
    PlayerControlSystem::get_instance()->initialize(1);
    Map::get_instance();

    logger.info("All systems initialized, entering main loop");

    auto pt = std::chrono::high_resolution_clock::now();  // the timestamp from
                                                          // the last frame
    // Loop continues until the window is closed
    // temporary code to add a moving entity
    Entity e = Entity();
    WorldObject wm = {vec2(1000, 0.0), vec2(38.0, 43.0), 0.0f, 1.0f};
    Movement m = {vec2(-100.0f, 100.0f), 0.0f};
    registry.world_objects.insert(e, wm);
    registry.movings.insert(e, m);
    PhysSystem::get_instance()->setup_box(e, wm);
    CollisionFilter& cf = registry.collision_filters.emplace(e);
    cf.layer = 1;
    cf.collides_with = {0, 1}; 

    registry.textures.emplace(
        e, RenderSystem::get_instance()->query_texture("green_dead"));

    // shouldn't collide
    Entity e_1 = Entity();
    WorldObject wm_1 = {vec2(450.0, 400.0), vec2(38.0, 43.0), 0.0f};
    Movement m_1 = {vec2(0.0f, 0.0f), 0.0f};
    registry.world_objects.insert(e_1, wm_1);
    registry.movings.insert(e_1, m_1);
    PhysSystem::get_instance()->setup_box(e_1, wm_1);
    CollisionFilter& cf_1 = registry.collision_filters.emplace(e_1);
    cf_1.layer = 0;
    cf_1.collides_with = {0, 1};
    registry.textures.emplace(
        e_1, RenderSystem::get_instance()->query_texture("green_dead"));

    // should collide
    Entity e_2 = Entity();
    WorldObject wm_2 = {vec2(0, 1000.0), vec2(38.0, 43.0), 0.0f, 0.0f};
    Movement m_2 = {vec2(100.0f, -100.0f), 0.0f};
    registry.world_objects.insert(e_2, wm_2);
    registry.movings.insert(e_2, m_2);
    PhysSystem::get_instance()->setup_box(e_2, wm_2);
     
    CollisionFilter& cf_2 = registry.collision_filters.emplace(e_2);
    cf_2.layer = 0;
    cf_2.collides_with = {0, 1};

    registry.textures.emplace(
        e_2, RenderSystem::get_instance()->query_texture("green_dead"));

    // legacy code
    registry.motions.emplace(e);
    registry.motions.emplace(e_1);
    registry.motions.emplace(e_2);

    while (!glfwWindowShouldClose(RenderSystem::get_instance()->get_window())) {
        // Poll for and process events (keyboard/mouse input, window resizing,
        // etc.)
        glfwPollEvents();

        auto nt = std::chrono::high_resolution_clock::now();  // current frame
                                                              // timestamp
        float elapsed_ms =
            (float)(std::chrono::duration_cast<std::chrono::microseconds>(nt -
                                                                          pt))
                .count() /
            1000.f;
        // logger.info("Elapsed time: " + std::to_string(elapsed_ms));
        WorldSystem::get_instance()->step(elapsed_ms);
        pt = nt;
    }

    return 0;
}
