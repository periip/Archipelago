#include <chrono>
#include <iostream>

#include "core/common.hpp"
#include "core/config.hpp"
#include "core/ecs/ecs.hpp"
#include "core/ecs/registry.hpp"
#include "core/format.hpp"
#include "core/image.hpp"
#include "core/logger.hpp"
#include "core/player.hpp"
#include "systems/systems.hpp"

int main() {
    Logger logger("Main");
    logger.info("Logger initialized");
    logger.trace("Trace shouldn't be printed with default logging level");

    // Make sure the registry is initialized before the player
    registry = ECSRegistry();
    logger.info("Hello " + std::to_string(registry.items.size()));
    g_player.initialize();

    Config config(config_path("core.json"));
    logger.info(config.to_json().dump(4));
    logger.info("Version: " + config.get<std::string>("version"));
    logger.info(format("test.value1: %d", config.get<int>("test", "value1")));
    logger.info("No key: " +
                config.get_optional<std::string>("nokey").value_or("default"));

    Image error(texture_path("error.png"));
    logger.info("Checking pixel value at (20, 20): " +
                std::string(error.get_pixel(20, 20)));

    WorldSystem::get_instance()->initialize(0.0f, 1.0f);
    HelloSystem::get_instance()->initialize(1, 1000.f);
    PhysSystem::get_instance()->initialize(2, 100.0f, vec2(1000.0f, 1100.0f));
    PlayerControlSystem::get_instance()->initialize(0);
    RenderSystem::get_instance()->initialize();

    logger.info("All systems initialized, entering main loop");

    // temporary code to add a moving entity
    Entity e = Entity();
    Transform transform = {vec3(1.0f, 1.0f, 0.0f), vec2(10.0f, 10.0f),
                           vec3(0.0f, 0.0f, 0.0f)};
    Motion m = Motion{transform, vec2(5.0f, 0.0f), vec2(0.0f, 0.0f), nullptr};
    registry.motions.insert(e, m);
    PhysSystem::get_instance()->setup_box(e, m);

    auto pt = std::chrono::high_resolution_clock::now();
    while (!glfwWindowShouldClose(RenderSystem::get_instance()->get_window())) {
        // Poll for and process events (keyboard/mouse input, window resizing,
        // etc.)
        glfwPollEvents();

        auto nt = std::chrono::high_resolution_clock::now();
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
