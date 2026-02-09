#include "demo_system.hpp"

#include "core/ecs/registry.hpp"
#include "core/player.hpp"
#include "render_system.hpp"
#include "systems/phys_system.hpp"

void DemoSystem::initialize(const int a_priority) {
    GameSystem::initialize(a_priority);

    spawn();

    logger = Logger("DemoSystem", LoggerCategory::System);
    logger.info("Successfully initialized DemoSystem");
}

void DemoSystem::spawn() {
    const auto twig = Entity();
    registry.interactables.emplace(twig);
    registry.items.insert(twig, {TWIG});
    Motion& m_t = registry.motions.insert(twig, {{400, 360}});
    Texture& t_t = registry.textures.emplace(
        twig, RenderSystem::get_instance()->query_texture("twig"));

    /*WorldObject wm = {WORLD_SPAWN, t.get_size(), vec2(1.0f), 0.0f, 1.f};
    Movement m = {vec2(0.0f, 0.0f), 0.0f};
    registry.world_objects.insert(_entity, wm);
    registry.movings.insert(_entity, m);
    PhysSystem::get_instance()->setup_box(_entity, wm);
    CollisionFilter& cf = registry.collision_filters.emplace(_entity);
    cf.layer = 1;
    cf.collides_with = {0, 1};*/

    WorldObject wm_t = {m_t.position, t_t.get_size(), vec2(1.0f), 0.0f, 0.f};
    registry.world_objects.insert(twig, wm_t);
    PhysSystem::get_instance()->setup_box(twig, wm_t);
    CollisionFilter cf = {0, {0, 1}};
    registry.collision_filters.insert(twig, cf);

    const auto pebble = Entity();
    registry.interactables.emplace(pebble);
    registry.items.insert(pebble, {PEBBLE});
    Motion& m_p = registry.motions.insert(pebble, {{320, 360}});
    Texture& t_p = registry.textures.emplace(
        pebble, RenderSystem::get_instance()->query_texture("pebble"));

    WorldObject wm_p = {m_p.position, t_p.get_size(), vec2(1.0f), 0.0f, 0.f};
    registry.world_objects.insert(pebble, wm_p);
    PhysSystem::get_instance()->setup_box(pebble, wm_p);
    registry.collision_filters.insert(pebble, cf);
}

std::string DemoSystem::get_system_name() {
    return "DemoSystem";
}

void DemoSystem::step(float dt) {}
