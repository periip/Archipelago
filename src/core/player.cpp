#include "player.hpp"

#include "ecs/registry.hpp"
#include "logger.hpp"
#include "systems/render_system.hpp"

void GlobalPlayer::initialize() {
    _entity = Entity();
    _motion = registry.motions.emplace(_entity, vec2(512.f, 350.f), 0, vec2(0.f), vec2(1.f));
    registry.textures.emplace(
        _entity,
        RenderSystem::get_instance()->query_texture("green_dead"));
}

GlobalPlayer::~GlobalPlayer() {
    registry.remove_all_components_of(_entity);
}

Entity GlobalPlayer::entity() {
    return _entity;
}

// Return the registry motion to stay synced
// Returning _motion doesn't sync with registry
Motion& GlobalPlayer::motion() { 
    return registry.motions.get(_entity);  
}

GlobalPlayer g_player;
