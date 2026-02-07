#include "player.hpp"

#include "ecs/registry.hpp"
#include "systems/render_system.hpp"

void GlobalPlayer::initialize() {
    _entity = Entity();
    registry.players.emplace(_entity);
    registry.motions.emplace(_entity, WORLD_SPAWN, 0, vec2(0.f), vec2(1.f));
    registry.textures.emplace(
        _entity, RenderSystem::get_instance()->query_texture("green_dead"));
}

Entity GlobalPlayer::entity() {
    return _entity;
}

Motion& GlobalPlayer::motion() const {
    return registry.motions.get(_entity);
}

GlobalPlayer g_player;
