#include "tile_repair_system.hpp"

void TileRepairSystem::initialize(int a_priority) {
    GameSystem::initialize(a_priority);
}

void TileRepairSystem::step(float /*dt*/) {
    registry.repairable_structures.for_each([&](const Entity& e, RepairableStruct& rs) {
        if (rs.completed) {
            return;
        }
        if (registry.repairables.has(e)) {
            const Repairable& rep = registry.repairables.get(e);
            if (rep.repaired) {
                for (const Entity tile_e : rs.repair_tiles) {
                    if (!registry.colliders.has(tile_e)) {
                        continue;
                    }
                    RepairableTile& rt = registry.repairable_tiles.get(tile_e);
                    registry.colliders.remove(tile_e);
                    registry.sprites.remove(tile_e);
                    registry.sprites.insert(tile_e,
                                            SpriteHandler::create_sprite(rt.rg_text, LayerType::GROUND_OBJECTS));
                }
                rs.completed = true;
            }
        }
    });
}

void TileRepairSystem::reset_all() {
    registry.repairable_structures.for_each([&](const Entity& e, RepairableStruct& rs) {
        if (!rs.completed) {
            return;
        }
        rs.completed = false;
        if (registry.repairables.has(e)) {
            Repairable& rep = registry.repairables.get(e);
            rep.repaired = false;
            for (const Entity tile_e : rs.repair_tiles) {
                if (registry.colliders.has(tile_e)) {
                    continue;
                }
                RepairableTile& rt = registry.repairable_tiles.get(tile_e);
                registry.colliders.insert(tile_e, {});
                registry.sprites.remove(tile_e);
                registry.sprites.insert(tile_e,
                                        SpriteHandler::create_sprite(rt.broken_text, LayerType::GROUND_OBJECTS));
            }
        }
    });
}

std::string TileRepairSystem::get_system_name() {
    return "TileRepairSystem";
}
