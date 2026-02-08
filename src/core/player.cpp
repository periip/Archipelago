#include "player.hpp"

#include "ecs/registry.hpp"
#include "logger.hpp"
#include "systems/render_system.hpp"
#include "systems/phys_system.hpp"

void GlobalPlayer::initialize() {
    vec2 offset = vec2(-10.f, 0);

    _entity = Entity();
    _motion =
        registry.motions.emplace(_entity, WORLD_SPAWN + offset, 0, vec2(0.f), vec2(1.f));
    registry.textures.emplace(
        _entity, RenderSystem::get_instance()->query_texture("green_dead"));

    /*WorldObject wm = {WORLD_SPAWN + offset, vec2(50.f), 0.0f, 1.f};
    Movement m = {vec2(0.0f, 0.0f), 0.0f};
    registry.world_objects.insert(_entity, wm);
    registry.movings.insert(_entity, m);
    PhysSystem::get_instance()->setup_box(_entity, wm);
    CollisionFilter& cf = registry.collision_filters.emplace(_entity);
    cf.layer = 1;
    cf.collides_with = {0};*/
}

GlobalPlayer::~GlobalPlayer() {
    registry.remove_all_components_of(_entity);
}

Entity GlobalPlayer::entity() {
    return _entity;
}

Motion& GlobalPlayer::motion() {
    return registry.motions.get(_entity);
}

GlobalPlayer g_player;
