#include <initializer_list>
#include <string_view>
#include <unordered_map>
#include <unordered_set>

#include "core/ecs/registry.hpp"
#include "core/ecs/spawn_defintions.hpp"
#include "core/map.hpp"
#include "core/player.hpp"
#include "core/spawn_point_generator.hpp"
#include "core/world_init.hpp"
#include "demo_system.hpp"
#include "physics/physics_system.hpp"
#include "puzzle/flashlight_puzzle_system.hpp"
#include "puzzle/maze_system.hpp"
#include "puzzle/moon_puzzle_system.hpp"
#include "puzzle/music_memory_puzzle_system.hpp"
#include "render/sprite_handler.hpp"
#include "tween/keyframes.hpp"

namespace {
constexpr float MIN_CHEST_SPAWN_DISTANCE = 20000.f;

struct ZoneObject {
    std::string layer_name;
    TiledObjectView object;
};

void append_layer_objects(Map* map, const std::string_view layer_name, std::vector<ZoneObject>& out) {
    const std::vector<TiledObjectView> layer_objects = map->get_layer_objects(layer_name);
    out.reserve(out.size() + layer_objects.size());
    for (const TiledObjectView& object : layer_objects) {
        out.push_back({std::string(layer_name), object});
    }
}

std::vector<ZoneObject> gather_zone_objects(Map* map, const std::initializer_list<std::string_view>& layer_names) {
    std::vector<ZoneObject> zones;
    for (const std::string_view layer_name : layer_names) {
        append_layer_objects(map, layer_name, zones);
    }
    return zones;
}

bool is_enabled_for_automation(Map* map, const ZoneObject& zone) {
    if (const auto enabled = map->get_object_property_bool(zone.object.raw, "auto_spawn")) {
        return *enabled;
    }
    return true;
}

const GroundItemSpawnDefinition* get_ground_item_spawn_definition(const std::string& spawn_id) {
    const auto it = ground_item_spawn_definitions.find(spawn_id);
    if (it == ground_item_spawn_definitions.end()) {
        return nullptr;
    }
    return &it->second;
}

const ResourceNodeSpawnDefinition* get_resource_node_spawn_definition(const std::string& spawn_id) {
    const auto it = resource_node_spawn_definitions.find(spawn_id);
    if (it == resource_node_spawn_definitions.end()) {
        return nullptr;
    }
    return &it->second;
}

const MapLocationSpawnDefinition* get_map_location_spawn_definition(const std::string& spawn_id) {
    const auto it = map_location_spawn_definitions.find(spawn_id);
    if (it == map_location_spawn_definitions.end()) {
        return nullptr;
    }
    return &it->second;
}

std::vector<Keyframe> build_death_tween_frames(const SpawnDeathTweenDefinition& tween, const vec2& spawn_point) {
    switch (tween.type) {
        case SpawnDeathTweenType::NONE:
            return {};
        case SpawnDeathTweenType::FADE_OUT:
            return TweenKeyframes::fade_out(tween.time);
        case SpawnDeathTweenType::SHRINK_TO_ZERO:
            return TweenKeyframes::shrink_to_zero(tween.time);
        case SpawnDeathTweenType::BOUNCE: {
            const vec2 target = tween.target_mode == SpawnTweenTargetMode::SPAWN_MINUS_OFFSET
                                    ? spawn_point - tween.target
                                    : tween.target;
            return TweenKeyframes::bounce(tween.time, target);
        }
        case SpawnDeathTweenType::FLOAT_POS: {
            const vec2 target = tween.target_mode == SpawnTweenTargetMode::SPAWN_MINUS_OFFSET
                                    ? spawn_point - tween.target
                                    : tween.target;
            return TweenKeyframes::float_pos(tween.time, target);
        }
        case SpawnDeathTweenType::FLOAT_AND_FADE: {
            const vec2 target = tween.target_mode == SpawnTweenTargetMode::SPAWN_MINUS_OFFSET
                                    ? spawn_point - tween.target
                                    : tween.target;
            return TweenKeyframes::float_and_fade(tween.time, target);
        }
        case SpawnDeathTweenType::TREE_FALL_AND_FADE:
            return TweenKeyframes::tree_fall_and_fade(tween.anchor);
    }
    return {};
}

void create_chests() {
    // do not spawn chests on the tutorial
    const vec2 world_spawn = g_player.get_world_spawn();
    auto& sand_tiles = Map::get_instance()->get_all_tiles("Beach");
    std::vector<vec2> valid_sand_tiles;
    for (const auto& tile : sand_tiles) {
        if (glm::distance2(tile, world_spawn) >= MIN_CHEST_SPAWN_DISTANCE) {
            valid_sand_tiles.push_back(tile);
        }
    }

    for (int i = 0; i < 5; i++) {
        auto loc = valid_sand_tiles[Randomizer::get_random_int(0, static_cast<int>(valid_sand_tiles.size()) - 1)];
        create_chest(loc, {{"SEASHELL", 1, 3, 1.f}});
    }
}
}  // namespace

void DemoSystem::spawn_resources() {
    Map* map = Map::get_instance();
    auto grass_tiles = map->get_valid_tiles("Grass");
    if (grass_tiles.empty()) {
        return;
    }

    spawn_fixed_position_objects();

    spawn_ground_items();
    spawn_resource_nodes();
}

void DemoSystem::spawn_world_objects() {
    Map* map = Map::get_instance();

    // Spawn the map, in the house
    create_ground_item("MAP", map->get_object_location("map"), "map", 1, MAP_SCALE);

    // Spawn the awake note
    create_note(map->get_object_location("awake_note"), "AWAKE");

    create_chests();
    create_old_man();
    spawn_bucket_near_well();
    create_final_chest();
    MusicMemoryPuzzleSystem::get_instance()->create_puzzle(map->get_object_location("music_puzzle"));
    MoonPuzzleSystem::get_instance()->create_puzzle(map->get_object_location("moon_ambush_puzzle"));
    const vec2 flashlight_puzzle_location = map->get_object_location("flashlight_puzzle");
    FlashlightPuzzleSystem::get_instance()->create_puzzle(flashlight_puzzle_location);
    create_note(flashlight_puzzle_location, "FLASHLIGHT");
    MazeSystem::get_instance()->create_puzzle(Map::get_instance()->get_maze("DesertMaze"), std::string("DesertMaze"));
}

/**
 * Tiled-driven spawn schema used by spawn_ground_items/spawn_resource_nodes/spawn_map_locations.
 *
 * Placement layers (object layers):
 * - ResourceNodeSpawnZones (resource node only)
 * - GroundItemSpawnZones (ground item only)
 *
 * Zone placement properties (consumed by Map/SpawnPointGenerator, required on zone objects):
 * - `layers` (string, comma-separated)
 * - `min_spacing` (int)
 * - `type` (string, spawn-channel id used by generate_resource_points)
 * - `density` (float)
 *
 * Required automation properties:
 * - ResourceNodeSpawnZones: `name` must match spawn_id in spawn_definitions
 * - GroundItemSpawnZones: `name` must match spawn_id in spawn_definitions
 * - Optional on all automation objects: `auto_spawn` (bool, default true)
 *
 * Spawn IDs are looked up from tables in `core/ecs/spawn_defintions.*`:
 * - Ground items: `fossil`
 * - Resource nodes: `tree`, `cactus`, `sandstone`, `sanddune`
 * - Map locations: `map`, `awake_note`
 */
void DemoSystem::spawn_ground_items() {
    Map* map = Map::get_instance();
    auto zones = gather_zone_objects(map, {"GroundItemSpawnZones"});
    std::vector<std::pair<std::string, const GroundItemSpawnDefinition*>> spawn_requests;
    std::unordered_set<std::string> seen_spawn_types;
    std::unordered_map<std::string, std::string> first_spawn_id_for_type;

    for (const ZoneObject& zone : zones) {
        if (!is_enabled_for_automation(map, zone)) {
            continue;
        }

        const auto spawn_type = map->get_object_property_string(zone.object.raw, "type");
        const auto spawn_id = zone.object.name;
        if (!spawn_type || spawn_id.empty()) {
            logger.warn("Skipping ground spawn zone '%s': name does not match spawn_id in definitions",
                        zone.object.name.c_str());
            continue;
        }

        const GroundItemSpawnDefinition* definition = get_ground_item_spawn_definition(spawn_id);
        if (!definition) {
            logger.warn("Skipping ground spawn zone '%s': unknown spawn_id '%s'", zone.object.name.c_str(),
                        spawn_id.c_str());
            continue;
        }

        const std::string& spawn_type_key = *spawn_type;
        auto [first_spawn_id_it, inserted_first] = first_spawn_id_for_type.emplace(spawn_type_key, spawn_id);
        if (!inserted_first && first_spawn_id_it->second != spawn_id) {
            logger.warn("Ground spawn type '%s' is shared by spawn_ids '%s' and '%s'; using the first definition only.",
                        spawn_type_key.c_str(), first_spawn_id_it->second.c_str(), spawn_id.c_str());
        }
        if (!seen_spawn_types.insert(spawn_type_key).second) {
            continue;
        }

        spawn_requests.emplace_back(spawn_type_key, definition);
    }

    for (const auto& [spawn_type, definition] : spawn_requests) {
        const std::vector<vec2> spawn_points = SpawnPointGenerator::get_instance()->generate_resource_points(
            spawn_type, definition->sampling_aabb, definition->sampling_scale);

        for (const vec2& point : spawn_points) {
            create_ground_item(definition->item_id, point, definition->sprite, definition->variants,
                               definition->item_scale, definition->drops);
        }
    }
}

void DemoSystem::spawn_resource_nodes() {
    Map* map = Map::get_instance();
    auto zones = gather_zone_objects(map, {"ResourceNodeSpawnZones"});
    std::vector<std::pair<std::string, const ResourceNodeSpawnDefinition*>> spawn_requests;
    std::unordered_set<std::string> seen_spawn_types;
    std::unordered_map<std::string, std::string> first_spawn_id_for_type;

    for (const ZoneObject& zone : zones) {
        if (!is_enabled_for_automation(map, zone)) {
            continue;
        }

        const auto spawn_type = map->get_object_property_string(zone.object.raw, "type");
        const auto spawn_id = zone.object.name;
        if (!spawn_type || spawn_id.empty()) {
            logger.warn("Skipping resource zone '%s': name does not match spawn_id in definitions",
                        zone.object.name.c_str());
            continue;
        }

        const ResourceNodeSpawnDefinition* definition = get_resource_node_spawn_definition(spawn_id);
        if (!definition) {
            logger.warn("Skipping resource zone '%s': unknown spawn_id '%s'", zone.object.name.c_str(),
                        spawn_id.c_str());
            continue;
        }

        const std::string& spawn_type_key = *spawn_type;
        auto [first_spawn_id_it, inserted_first] = first_spawn_id_for_type.emplace(spawn_type_key, spawn_id);
        if (!inserted_first && first_spawn_id_it->second != spawn_id) {
            logger.warn(
                "Resource spawn type '%s' is shared by spawn_ids '%s' and '%s'; using the first definition only.",
                spawn_type_key.c_str(), first_spawn_id_it->second.c_str(), spawn_id.c_str());
        }
        if (!seen_spawn_types.insert(spawn_type_key).second) {
            continue;
        }

        spawn_requests.emplace_back(spawn_type_key, definition);
    }

    for (const auto& [spawn_type, definition] : spawn_requests) {
        AABB sampling_aabb = definition->sampling_aabb;
        if (definition->sampling_aabb_from_mesh && !definition->coll_mesh.empty()) {
            const Sprite preview = SpriteHandler::create_sprite("resources/" + definition->sprite, LayerType::OBJECTS);
            const TriangleMesh& preview_mesh =
                PhysicsSystem::get_instance()->get_new_coll_mesh(definition->coll_mesh, preview.texture);
            sampling_aabb = PhysicsSystem::generate_aabb_from_mesh(preview_mesh);
        }
        const std::vector<vec2> spawn_points =
            SpawnPointGenerator::get_instance()->generate_resource_points(spawn_type, sampling_aabb, definition->scale);

        for (const vec2& point : spawn_points) {
            const std::vector<Keyframe> death_frames = build_death_tween_frames(definition->death_tween, point);
            create_resource_node(definition->node_id, definition->drops, point, definition->scale, definition->health,
                                 definition->sprite, definition->variants, definition->coll_mesh, death_frames,
                                 definition->particle_type, definition->particle_probability, definition->node_aabb);
        }
    }
}
