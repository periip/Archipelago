#include "systems/hello_system.hpp"

#include <iostream>

#include "core/ecs/registry.hpp"
#include "core/format.hpp"
#include "core/randomizer.hpp"
#include "systems/render_system.hpp"
#include "systems/world_system.hpp"
#include "tween/easing_functions.hpp"

void HelloSystem::initialize(int a_priority, float a_interval) {
    // Initialize member variables
    interval = a_interval;
    timer = 0.0f;

    // Don't forget to initialize a logger for the system. The name of the
    // logger helps you identify which system is logging messages.
    logger = Logger("HelloSystem");

    // !!!IMPORTANT!!!: remember to call base class initialization to finish off
    // the initialization process!
    GameSystem::initialize(a_priority);

    logger.info("Successfully initialized HelloSystem");
}

void HelloSystem::step(float dt) {
    timer += dt;
    if (timer >= interval) {
        logger.info("Hello, World!");
        timer = 0.0f;

        auto test_object = Entity();
        registry.motions.emplace(test_object,
                                 vec2(Randomizer::get_random_float(0, 1280),
                                      Randomizer::get_random_float(0, 720)),
                                 0, vec2(0.f), vec2(1.f));
        registry.textures.emplace(
            test_object,
            RenderSystem::get_instance()->query_texture("green_dead"));
        registry.tweens.emplace(
            test_object, true,
            std::vector<Keyframe>{
                Keyframe(),
                Keyframe(2000.f, vec3(0.f), vec2(2.f), vec3(0.f),
                         vec4(1.f, 0.f, 0.f, 1.f), &EasingFunctions::linear),
                Keyframe(5000.f, vec3(50.f, 0.f, 0.f), vec2(5.f),
                         vec3(0.f, 0.f, 90.f), vec4(1.f, 0.f, 0.f, 0.f))});

        for (int i = 0; i < registry.motions.size(); i++) {
            auto& e = registry.motions.entities[i];
            auto& c = registry.motions.components[i];
            logger.info(
                format("Entity %d has motion component (position: %f, %f)",
                       e.id(), c.position.x, c.position.y));
        }
    }
}
