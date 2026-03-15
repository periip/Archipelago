#include "tide_system.hpp"

#include "core/map.hpp"
#include "systems.hpp"

void TideSystem::initialize(int a_priority) {
    water_levels = {};
    current_tide_level = 0;
    GameSystem::initialize(a_priority);
}

void TideSystem::step(float dt) {
    (void)dt;  // shut up clangtidy

    const WorldTime& wt = TimeSystem::get_instance()->world;

    if (wt.tide == TideState::INCREASING) {
        if (water_levels.find(current_tide_level) != water_levels.end()) {
            for (const TideTile& tt : water_levels.at(current_tide_level)) {
                place_tide_tile(tt);
            }
            current_tide_level++;
        }
    }

    if (wt.tide == TideState::DECREASING) {
        current_tide_level--;
        if (water_levels.find(current_tide_level) != water_levels.end()) {
            for (const TideTile& tt : water_levels[current_tide_level]) {
                remove_tide_tile(tt);
            }
        }
    }

    if (wt.tide == TideState::LOW) {
        current_tide_level = 0;
    }
}

void TideSystem::register_tide_tile(glm::vec2 tile_loc, int water_depth, int directionality) {
    std::vector<TideTile> tide_level =
        (water_levels.find(water_depth) == water_levels.end()) ? std::vector<TideTile>() : water_levels[water_depth];

    const ivec2 pos_ivec = Map::get_instance()->position_to_tile_coords(tile_loc);
    const TideTile tt = TideTile{pos_ivec, directionality};

    tide_level.push_back(tt);

    water_levels[water_depth] = tide_level;
}

void TideSystem::place_tide_tile(const TideTile& tt) {
    /*const ivec2 map_pos_ivec = Map::get_instance()->position_to_tile_coords(map_position);
    for (int i = -1; i < 1; i++) {
        for (int j = -3; j < 4; j++) {
            const vec2 water_pos = Map::get_instance()->tile_coords_to_position(map_pos_ivec + ivec2(i, j));
            Entity e_water = Entity();
            const Transform& t = registry.transforms.emplace(e_water, water_pos, 0.f, vec2(1.f));
            const Sprite& sp = registry.sprites.insert(
                e_water, SpriteHandler::create_sprite("beach_animation_tiles/water_default", LayerType::OBJECTS));
            auto aabb = AABB();
            std::unordered_map<CollisionType, TriangleMesh> mesh_bounds = {};
            const Collider col = {aabb, mesh_bounds};
            registry.colliders.insert(e_water, col);

            registry.unstoppables.emplace(e_water);
            registry.motions.emplace(e_water, vec2(2.5f, 0.0));
        }
    }*/

    const Entity tide_e = Entity();

    const TideTile tt_copy = (tt);

    registry.tide_tiles.insert(tide_e, tt_copy);

    const vec2 tide_pos = Map::get_instance()->tile_coords_to_position(tt_copy.tile_coords_pos);

    const Transform& t = registry.transforms.emplace(tide_e, tide_pos, 0.f, vec2(1.f));
    const Sprite& sp = registry.sprites.insert(
        tide_e, SpriteHandler::create_sprite("beach_animation_tiles/water_default", LayerType::OBJECTS));
    const auto aabb = AABB();
    const std::unordered_map<CollisionType, TriangleMesh> mesh_bounds = {};
    const Collider col = {aabb, mesh_bounds};
    registry.colliders.insert(tide_e, col);

    // destroy affected ground_items
    const std::vector<Entity> occluded_items = PhysicsSystem::get_instance()->get_items_within(tide_e, t);
    for (const Entity& item_e : occluded_items) {
        CleanupSystem::get_instance()->to_remove.emplace(item_e);
    }

    // displace/destroy collidable objects
    const std::vector<Entity> displaced_objects = PhysicsSystem::get_instance()->get_all_overlapping(tide_e, t);
    for (const Entity& object_e : displaced_objects) {
        if (registry.motions.has(object_e)) {
            Transform& object_t = registry.transforms.get(object_e);
            do {
                object_t.position += vec2(16.f) * DIR_TO_VEC[tt_copy.directionality];
            } while (PhysicsSystem::get_instance()->check_collisions(object_e, object_t));
        } else {
            CleanupSystem::get_instance()->to_remove.emplace(object_e);
        }
    }
}

void TideSystem::remove_tide_tile(const TideTile& tt) {
    registry.tide_tiles.for_each([&](const Entity& e, const TideTile& tt_o) {
        if (tt == tt_o) {
            CleanupSystem::get_instance()->to_remove.emplace(e);
        }
    });
}

// Entity TideSystem::tide_at(glm::ivec2 tile_coord) {
//     for () }

std::string TideSystem::get_system_name() {
    return "TideSystem";
}
