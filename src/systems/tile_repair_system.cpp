#include "tile_repair_system.hpp"

void TileRepairSystem::initialize(int a_priority) {
    GameSystem::initialize(a_priority);
}

void TileRepairSystem::step(float /*dt*/) {
    registry.repairable_tiles.for_each([&](const Entity& e, RepairableTile& rt) {
        if (registry.repairables.has(e)) {
            const Repairable& rep = registry.repairables.get(e);
            if (rep.repaired) {
                registry.sprites.remove(e);
                registry.sprites.insert(e, SpriteHandler::create_sprite(rt.rg_text, LayerType::GROUND_OBJECTS));
                registry.colliders.remove(e);
                registry.repairable_tiles.remove(e);
            }
        }
    });
}

std::string TileRepairSystem::get_system_name() {
    return "TileRepairSystem";
}
