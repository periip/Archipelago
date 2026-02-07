#include "demo_system.hpp"

#include "core/ecs/registry.hpp"
#include "core/player.hpp"
#include "render_system.hpp"

void DemoSystem::initialize(const int a_priority) {
    GameSystem::initialize(a_priority);

    spawn();

    logger = Logger("DemoSystem", LoggerCategory::System);
    logger.info("Successfully initialized DemoSystem");
}

void DemoSystem::spawn() {
    const auto nearby = Entity();
    registry.interactables.emplace(nearby);
    registry.collectables.emplace(nearby);
    registry.motions.insert(nearby, {{400, 360}});
    registry.textures.emplace(
        nearby, RenderSystem::get_instance()->query_texture("error"));
}

std::string DemoSystem::get_system_name() {
    return "DemoSystem";
}

void DemoSystem::step(float dt) {}
