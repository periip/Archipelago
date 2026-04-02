#include "core/ecs/registry.hpp"
#include "core/map.hpp"
#include "core/player.hpp"
#include "core/spawn_point_generator.hpp"
#include "core/world_init.hpp"
#include "demo_system.hpp"
#include "physics/physics_system.hpp"
#include "puzzle/flashlight_puzzle_system.hpp"
#include "puzzle/moon_puzzle_system.hpp"
#include "puzzle/music_memory_puzzle_system.hpp"
#include "tween/keyframes.hpp"

namespace {
constexpr float MIN_CHEST_SPAWN_DISTANCE = 20000.f;
}

void DemoSystem::spawn() {
    Map* map = Map::get_instance();
    auto grass_tiles = map->get_valid_tiles("Grass");
    if (grass_tiles.empty()) {
        return;
    }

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
                             "pixel_16_woods/round_tree", "arch_round_tree",
                             TweenKeyframes::tree_fall_and_fade(vec2(-3.f, -TILE_SIZE * 0.5f * 36.f / 28.f)), "LEAF",
                             0.3f);
    }

    // generate cacti
    const AABB cactus_aabb = {3, 4, 2, 2};
    const std::vector<vec2> cactus_tiles =
        SpawnPointGenerator::get_instance()->generate_resource_points("cactus", cactus_aabb, 1.f);
    for (const auto& loc : cactus_tiles) {
        const int type = Randomizer::get_random_int(1, 5);
        std::vector<DropEntry> drops = {{"CACTUS_SPINE", 1, 3, 1.f}};
        if (type % 3 == 2) {
            drops.push_back({"PRICKLY_PEAR", 3, 3, 1.f});
        }
        create_resource_node("CACTUS", drops, loc, 1.f, 2, "desert_cacti/cactus" + std::to_string(type), "",
                             TweenKeyframes::bounce(0.5f, loc - vec2(10.f, 0.f)), "", 1.f, cactus_aabb);
    }

    // spawn desert rocks
    const std::vector<vec2> sandstone_tiles =
        SpawnPointGenerator::get_instance()->generate_resource_points("sandstone", cactus_aabb, 1.f);
    for (const auto& loc : sandstone_tiles) {
        const std::vector<DropEntry> drops = {{"ROCK", 2, 4, 1.f}, {"FLINT", 1, 2, 1.f}};
        // TODO(peyton): do the same variation logic for resource nodes
        create_resource_node("SANDSTONE", drops, loc, 1.f, 8,
                             "sandstone_rocks/rocks" + std::to_string(Randomizer::get_random_int(1, 3)), "",
                             TweenKeyframes::fade_out(1.f), "");
    }

    const std::vector<vec2> sanddune_tiles =
        SpawnPointGenerator::get_instance()->generate_resource_points("sanddune", cactus_aabb, 1.f);
    for (const auto& loc : sanddune_tiles) {
        create_resource_node("SAND_DUNE", {{"SAND", 2, 4, 1.f}}, loc, 1.f, 1, "sanddune", "",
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
