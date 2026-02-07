#include "player.hpp"

#include "ecs/registry.hpp"
#include "logger.hpp"
#include "systems/render_system.hpp"

void GlobalPlayer::initialize() {
    _entity = Entity();
    _motion =
        registry.motions.emplace(_entity, WORLD_SPAWN, 0, vec2(0.f), vec2(1.f));
    Inventory inv;
    inv.max_stacks = INVENTORY_SIZE;
    inv.used_stacks = 0;
    registry.inventories.insert(_entity, inv);
    registry.textures.emplace(
        _entity, RenderSystem::get_instance()->query_texture("green_dead"));

    logger = Logger("GlobalPlayer", LoggerCategory::Core);
    logger.info("Player initialized");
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

Inventory& GlobalPlayer::inventory() {
    return registry.inventories.get(_entity);
}

GlobalPlayer g_player;
