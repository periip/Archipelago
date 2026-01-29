#include <chrono>
#include <iostream>

#include "core/common.hpp"
#include "core/image.hpp"
#include "core/logger.hpp"
#include "systems/systems.hpp"

struct Position {
    float x;
    float y;

    Position(float x = 0, float y = 0) : x(x), y(y) {}
};

int main() {
    Logger logger("Main");
    logger.info("Logger initialized");
    logger.trace("Trace shouldn't be printed with default logging level");

    std::ifstream f(PROJECT_SOURCE_DIR + std::string("configs/core.json"));
    json data = json::parse(f);
    logger.info("Version: " + data["version"].get<std::string>());

    Image error("assets/error.png");
    logger.info("Checking pixel value at (20, 20): " +
                std::string(error.get_pixel(20, 20)));

    WorldSystem::get_instance()->initialize(0.0f, 1.0f);
    HelloSystem::get_instance()->initialize(1, 1000.f);
    RenderSystem::get_instance()->initialize(-1);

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

    // Very minimal demonstration of what EnTT does
    entt::registry registry;
    for (auto i = 0; i < 5; i++) {
        const auto entity = registry.create();
        registry.emplace<Position>(entity, i + 1, (i + 1) * (i + 1));
    }

    auto view = registry.view<Position>();
    for (auto entity : view) {
        auto [position] = view.get(entity);
        std::cout << position.x << ' ' << position.y << std::endl;
    }

    return 0;
}