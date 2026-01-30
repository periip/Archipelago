#include <chrono>
#include <iostream>

#include "core/common.hpp"
#include "core/config.hpp"
#include "core/ecs/ecs.hpp"
#include "core/format.hpp"
#include "core/image.hpp"
#include "core/logger.hpp"
#include "systems/systems.hpp"

int main() {
    Logger logger("Main");
    logger.info("Logger initialized");
    logger.trace("Trace shouldn't be printed with default logging level");

    Config config(config_path("core.json"));
    logger.info(config.to_json().dump(4));
    logger.info("Version: " + config.get<std::string>("version").value());
    logger.info(
        format("test.value1: %d", config.get<int>("test", "value1").value()));
    logger.info("No key: " +
                config.get<std::string>("nokey").value_or("default"));

    Image error("assets/error.png");
    logger.info("Checking pixel value at (20, 20): " +
                std::string(error.get_pixel(20, 20)));

    WorldSystem::get_instance()->initialize(0.0f, 1.0f);
    HelloSystem::get_instance()->initialize(1, 1000.f);
    RenderSystem::get_instance()->initialize(-1);

    logger.info("All systems initialized, entering main loop");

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

    auto registry = Registry::get_instance();
    for (int i = 0; i < 10; i++) {
        auto entity = Entity();
        registry->insert<Position>(entity, Position());
        if (i & 1) {
            registry->insert<Inflatable>(entity, {});
        }
    }

    return 0;
}