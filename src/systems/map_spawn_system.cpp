#include <initializer_list>
#include <string_view>

#include "core/ecs/registry.hpp"
#include "core/ecs/spawn_defintions.hpp"
#include "core/map.hpp"
#include "core/player.hpp"
#include "core/spawn_point_generator.hpp"
#include "core/world_init.hpp"
#include "demo_system.hpp"
#include "physics/physics_system.hpp"
#include "puzzle/flashlight_puzzle_system.hpp"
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
}  // namespace

void DemoSystem::spawn() {
    Map* map = Map::get_instance();
    auto grass_tiles = map->get_valid_tiles("Grass");
    if (grass_tiles.empty()) {
        return;
    }

    spawn_ground_items();
    spawn_resource_nodes();
    spawn_map_locations();

    // Spawn 100 twigs
    for (int i = 0; i < 100; i++) {
        auto loc = grass_tiles[Randomizer::get_random_int(0, static_cast<int>(grass_tiles.size()) - 1)];
        create_ground_item("TWIG", loc, "twig", 2, TWIG_SCALE);
    }

    // Spawn 100 pebbles
    for (int i = 0; i < 100; i++) {
        auto loc = grass_tiles[Randomizer::get_random_int(0, static_cast<int>(grass_tiles.size()) - 1)];
        create_ground_item("PEBBLE", loc, "pebble", 1, PEBBLE_SCALE);
    }

    // Generate tree spawn points in zones
    const Sprite tree_sprite = SpriteHandler::create_sprite("resources/pixel_16_woods/round_tree", LayerType::OBJECTS);
    const TriangleMesh& tree_mesh =
        PhysicsSystem::get_instance()->get_new_coll_mesh("arch_round_tree", tree_sprite.texture);
    const AABB tree_aabb = PhysicsSystem::generate_aabb_from_mesh(tree_mesh);
    const std::vector<vec2> tree_tiles =
        SpawnPointGenerator::get_instance()->generate_resource_points("tree", tree_aabb, TREE_SCALE);

    for (const auto& loc : tree_tiles) {
        create_resource_node("TREE", {{"LOG", 2, 4, 1.f}, {"APPLE", 0, 2, 0.4f}}, loc, TREE_SCALE, 5,
                             "pixel_16_woods/round_tree", 1, "arch_round_tree",
                             TweenKeyframes::tree_fall_and_fade(vec2(-3.f, -TILE_SIZE * 0.5f * 36.f / 28.f)), "LEAF",
                             0.3f);
    }

    // generate cacti
    const AABB cactus_aabb = {3, 4, 2, 2};
    const std::vector<vec2> cactus_tiles =
        SpawnPointGenerator::get_instance()->generate_resource_points("cactus", cactus_aabb, 1.f);
    for (const auto& loc : cactus_tiles) {
        const std::vector<DropEntry> drops = {{"CACTUS_SPINE", 1, 3, 1.f}, {"PRICKLY_PEAR", 3, 3, 0.4f}};
        create_resource_node("CACTUS", drops, loc, 1.f, 2, "desert_cacti/cactus", 5, "",
                             TweenKeyframes::bounce(0.5f, loc - vec2(10.f, 0.f)), "", 1.f, cactus_aabb);
    }

    // spawn desert rocks
    const std::vector<vec2> sandstone_tiles =
        SpawnPointGenerator::get_instance()->generate_resource_points("sandstone", cactus_aabb, 1.f);
    for (const auto& loc : sandstone_tiles) {
        const std::vector<DropEntry> drops = {{"ROCK", 2, 4, 1.f}, {"FLINT", 1, 2, 1.f}};
        create_resource_node("SANDSTONE", drops, loc, 1.f, 8, "sandstone_rocks/rocks", 3, "",
                             TweenKeyframes::fade_out(1.f), "");
    }

    const std::vector<vec2> sanddune_tiles =
        SpawnPointGenerator::get_instance()->generate_resource_points("sanddune", cactus_aabb, 1.f);
    for (const auto& loc : sanddune_tiles) {
        create_resource_node("SAND_DUNE", {{"SAND", 2, 4, 1.f}}, loc, 1.f, 1, "sanddune", 1, "",
                             TweenKeyframes::fade_out(1.f), "");
    }

    // fossil
    const std::vector<vec2> fossil_tiles =
        SpawnPointGenerator::get_instance()->generate_resource_points("fossil", cactus_aabb, 1.f);
    for (const auto& loc : fossil_tiles) {
        create_ground_item("BONE", loc, "fossils/fossil", 4, 1.5f);
    }

    // Spawn 25 seashells
    auto& sand_tiles = Map::get_instance()->get_all_tiles("Beach");
    for (int i = 0; i < 25; i++) {
        auto loc = sand_tiles[Randomizer::get_random_int(0, static_cast<int>(sand_tiles.size()) - 1)];
        create_ground_item("SEASHELL", loc, "seashell", 1, SEASHELL_SCALE);
    }

    // do not spawn chests on the tutorial
    const vec2 world_spawn = g_player.get_world_spawn();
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
    // Spawn the map, in the house
    create_ground_item("MAP", map->get_object_location("map"), "map", 1, MAP_SCALE);

    // Spawn the awake note
    auto awake_note = create_ground_item("NOTE", map->get_object_location("awake_note"), "note", 1, 0.5f);
    registry.note_items.insert(awake_note, {"AWAKE"});

    // Why am I in here again... Can we genuinly move away from DemoSystem?
    create_old_man();
    create_final_chest();
    spawn_fixed_position_objects();
    MusicMemoryPuzzleSystem::get_instance()->create_puzzle(map->get_object_location("music_puzzle"));
    MoonPuzzleSystem::get_instance()->create_puzzle(map->get_object_location("moon_ambush_puzzle"));
    FlashlightPuzzleSystem::get_instance()->create_puzzle(map->get_object_location("flashlight_puzzle"));
}

/**
 * Tiled-driven spawn schema used by spawn_ground_items/spawn_resource_nodes/spawn_map_locations.
 *
 * Placement layers (object layers):
 * - ResourceNodeSpawnZones (resource node only)
 * - GroundItemSpawnZones (ground item only)
 * - MapLocationSpawnPoints (exact-point map locations)
 *
 * Zone placement properties (consumed by Map/SpawnPointGenerator, required on zone objects):
 * - `layers` (string, comma-separated)
 * - `min_spacing` (int)
 * - `type` (string, spawn-channel id used by generate_resource_points)
 * - `density` (float)
 *
 * Required automation properties:
 * - ResourceNodeSpawnZones: `spawn_id`
 * - GroundItemSpawnZones: `spawn_id`
 * - MapLocationSpawnPoints: `spawn_id`
 * - Optional on all automation objects: `auto_spawn` (bool, default true)
 *
 * Spawn IDs are looked up from typed tables in `core/ecs/spawn_defintions.*`:
 * - Ground items: `fossil`
 * - Resource nodes: `tree`, `cactus`, `sandstone`, `sanddune`
 * - Map locations: `map`, `awake_note`
 */
void DemoSystem::spawn_ground_items() {
    Map* map = Map::get_instance();
    auto zones = gather_zone_objects(map, {"GroundItemSpawnZones"});

    for (const ZoneObject& zone : zones) {
        if (!is_enabled_for_automation(map, zone)) {
            continue;
        }

        const auto spawn_type = map->get_object_property_string(zone.object.raw, "type");
        const auto spawn_id = map->get_object_property_string(zone.object.raw, "spawn_id");
        if (!spawn_type || !spawn_id) {
            logger.warn("Skipping ground spawn zone '%s': required attrs type/spawn_id missing",
                        zone.object.name.c_str());
            continue;
        }

        const GroundItemSpawnDefinition* definition = get_ground_item_spawn_definition(*spawn_id);
        if (!definition) {
            logger.warn("Skipping ground spawn zone '%s': unknown spawn_id '%s'", zone.object.name.c_str(),
                        spawn_id->c_str());
            continue;
        }

        const std::vector<vec2> spawn_points = SpawnPointGenerator::get_instance()->generate_resource_points(
            *spawn_type, definition->sampling_aabb, definition->sampling_scale);

        for (const vec2& point : spawn_points) {
            create_ground_item(definition->item_id, point, definition->sprite, definition->variants,
                               definition->item_scale);
        }
    }
}

void DemoSystem::spawn_resource_nodes() {
    Map* map = Map::get_instance();
    auto zones = gather_zone_objects(map, {"ResourceNodeSpawnZones"});

    for (const ZoneObject& zone : zones) {
        if (!is_enabled_for_automation(map, zone)) {
            continue;
        }

        const auto spawn_type = map->get_object_property_string(zone.object.raw, "type");
        const auto spawn_id = map->get_object_property_string(zone.object.raw, "spawn_id");
        if (!spawn_type || !spawn_id) {
            logger.warn("Skipping resource zone '%s': required attrs type/spawn_id missing", zone.object.name.c_str());
            continue;
        }

        const ResourceNodeSpawnDefinition* definition = get_resource_node_spawn_definition(*spawn_id);
        if (!definition) {
            logger.warn("Skipping resource zone '%s': unknown spawn_id '%s'", zone.object.name.c_str(),
                        spawn_id->c_str());
            continue;
        }

        AABB sampling_aabb = definition->sampling_aabb;
        if (definition->sampling_aabb_from_mesh && !definition->coll_mesh.empty()) {
            const Sprite preview = SpriteHandler::create_sprite("resources/" + definition->sprite, LayerType::OBJECTS);
            const TriangleMesh& preview_mesh =
                PhysicsSystem::get_instance()->get_new_coll_mesh(definition->coll_mesh, preview.texture);
            sampling_aabb = PhysicsSystem::generate_aabb_from_mesh(preview_mesh);
        }
        const std::vector<vec2> spawn_points = SpawnPointGenerator::get_instance()->generate_resource_points(
            *spawn_type, sampling_aabb, definition->scale);

        for (const vec2& point : spawn_points) {
            const std::vector<Keyframe> death_frames = build_death_tween_frames(definition->death_tween, point);
            create_resource_node(definition->node_id, definition->drops, point, definition->scale, definition->health,
                                 definition->sprite, definition->variants, definition->coll_mesh, death_frames,
                                 definition->particle_type, definition->particle_probability, definition->node_aabb);
        }
    }
}

void DemoSystem::spawn_map_locations() {
    const Map* map = Map::get_instance();
    for (const TiledObjectView& object : map->get_layer_objects("MapLocationSpawnPoints")) {
        if (const auto enabled = map->get_object_property_bool(object.raw, "auto_spawn"); enabled && !*enabled) {
            continue;
        }

        const auto spawn_id = map->get_object_property_string(object.raw, "spawn_id");
        if (!spawn_id) {
            logger.warn("Skipping map location '%s': required attr spawn_id missing", object.name.c_str());
            continue;
        }

        const MapLocationSpawnDefinition* definition = get_map_location_spawn_definition(*spawn_id);
        if (!definition) {
            logger.warn("Skipping map location '%s': unknown spawn_id '%s'", object.name.c_str(), spawn_id->c_str());
            continue;
        }

        const Entity spawned_item = create_ground_item(definition->item_id, object.position, definition->sprite,
                                                       definition->variants, definition->scale);

        if (definition->note_id.has_value()) {
            registry.note_items.insert(spawned_item, {*definition->note_id});
        }
    }
}
