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

    // Make sure the registry is initialized before the player
    registry = ECSRegistry();
    logger.info("Hello " + std::to_string(registry.items.size()));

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
    RenderSystem::get_instance()->initialize();
    PhysicsSystem::get_instance()->initialize(0);
    PlayerControlSystem::get_instance()->initialize(0);
    ProximitySystem::get_instance()->initialize(0);
    DemoSystem::get_instance()->initialize(0);
    Map::get_instance();

    logger.info("All systems initialized, entering main loop");

    auto pt = std::chrono::high_resolution_clock::now();  // the timestamp from
                                                          // the last frame
    // Loop continues until the window is closed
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
