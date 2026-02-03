#include "player.hpp"
#include "ecs/registry.hpp"

GlobalPlayer& GlobalPlayer::initialize() {
    _entity = Entity();
    _motion = registry.motions.emplace(_entity);
    return *this;
}

GlobalPlayer::~GlobalPlayer() {
    registry.remove_all_components_of(_entity);
}

Entity GlobalPlayer::entity() {
    return _entity;
}

Motion& GlobalPlayer::motion() {
    return _motion;
}

GlobalPlayer& g_player = GlobalPlayer::get_instance()->initialize();
