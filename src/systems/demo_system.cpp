#include "demo_system.hpp"

#include "core/common.hpp"
#include "core/ecs/item_definitions.hpp"
#include "core/ecs/registry.hpp"
#include "core/map.hpp"
#include "core/player.hpp"
#include "core/randomizer.hpp"
#include "render/layers.hpp"
#include "render/sprite_handler.hpp"
#include "systems/physics/physics_system.hpp"

void DemoSystem::initialize(const int a_priority) {
    spawn();
    GameSystem::initialize(a_priority);
}

void DemoSystem::spawn() {
    auto& grass_tiles = Map::get_instance()->get_all_tiles(TileType::GRASS);
    // Spawn 100 twigs
    for (int i = 0; i < 100; i++) {
        auto loc = grass_tiles[Randomizer::get_random_int(0, static_cast<int>(grass_tiles.size()) - 1)];
        const auto twig = Entity();
        registry.interactables.emplace(twig);
        registry.items.insert(twig, {TWIG});
        registry.transforms.emplace(twig, vec2(loc), Randomizer::get_random_float(0.f, 360.f));
        registry.proximities.insert(twig, {5.f});
        registry.sprites.insert(twig, SpriteHandler::create_sprite(std::string("twig") + (i % 2 == 0 ? "" : "_2"),
                                                                   LayerType::GROUND_OBJECTS));
    }
    // Spawn 100 pebbles
    for (int i = 0; i < 100; i++) {
        auto loc = grass_tiles[Randomizer::get_random_int(0, static_cast<int>(grass_tiles.size()) - 1)];
        const auto pebble = Entity();
        registry.interactables.emplace(pebble);
        registry.items.insert(pebble, {PEBBLE});
        registry.transforms.emplace(pebble, vec2(loc), 0.f);
        registry.proximities.insert(pebble, {5.f});
        registry.sprites.insert(pebble, SpriteHandler::create_sprite(std::string("pebble") + (i % 2 == 0 ? "" : "_2"),
                                                                     LayerType::GROUND_OBJECTS));
    }
    // Spawn 50 trees
    for (int i = 0; i < 50; i++) {
        auto loc = grass_tiles[Randomizer::get_random_int(0, static_cast<int>(grass_tiles.size()) - 1)];
        const auto tree = Entity();
        registry.interactables.emplace(tree, std::vector<ItemType>{WOODEN_AXE});
        registry.items.insert(tree, {LOG});
        const Transform& tree_t = registry.transforms.emplace(tree, vec2(loc), 0.f, vec2(2.5f));
        AABB& b = registry.aabbs.emplace(tree);
        b.top_left = vec2(-2.5f, 2.5f);
        b.top_right = vec2(2.5f, 2.5f);
        b.bottom_left = vec2(-2.5f, -2.5f);
        b.bottom_right = vec2(2.5f, -2.5f);

        // REVIEWS: COMMENT/UNCOMMENT THIS TO COMPARE WITH AND WITHOUT TRIANGLEMESH ENABLED FOR TREE
        // test of triangles
        const MeshPoint top_center = {vec2(0.f, 1.f)};
        const MeshPoint bottom_center = {vec2(0.f, -1.f)};
        const MeshPoint left_center = {vec2(-1.f, 0.f)};
        const MeshPoint right_center = {vec2(1.f, 0.f)};
        const Triangle t_1 = {{top_center, left_center, right_center}};
        const Triangle t_2 = {{bottom_center, left_center, right_center}};
        const TriangleMesh tm = {{t_1, t_2}};
        TriangleMesh& tree_tm = registry.trigmeshes.insert(tree, tm);
        PhysicsSystem::get_instance()->update_mesh(tree_tm, tree_t);

        /*logger.info("Tree origin at @%f,%f", tree_t.position.x, tree_t.position.y);
        for (Triangle& trig : tree_tm.trigs) {
            for (MeshPoint& mp : trig.points) {
                logger.info("LocalPos @%f,%f", mp.local_pos.x, mp.local_pos.y);
                logger.info("WorldPos @%f,%f", mp.world_pos.x, mp.world_pos.y);
            }
        }*/

        registry.proximities.insert(tree, {5.f});
        registry.sprites.insert(tree, SpriteHandler::create_sprite("tree", LayerType::OBJECTS));
    }

    // spawn 50 bushes
    for (int i = 0; i < 50; i++) {
        auto loc = grass_tiles[Randomizer::get_random_int(0, static_cast<int>(grass_tiles.size()) - 1)];
        const auto tree = Entity();
        registry.transforms.emplace(tree, vec2(loc), 0.f, vec2(1.f));
        registry.sprites.insert(tree, SpriteHandler::create_sprite("pixel_16_woods/bush", LayerType::OBJECTS));
    }

    // Spawn 25 seashells
    auto& sand_tiles = Map::get_instance()->get_all_tiles(TileType::SAND);
    for (int i = 0; i < 25; i++) {
        auto loc = sand_tiles[Randomizer::get_random_int(0, static_cast<int>(sand_tiles.size()) - 1)];
        const auto seashell = Entity();
        registry.interactables.emplace(seashell);
        registry.items.insert(seashell, {SEASHELL});
        registry.transforms.emplace(seashell, vec2(loc), Randomizer::get_random_float(0.f, 360.f));
        registry.proximities.insert(seashell, {5.f});
        registry.sprites.insert(seashell, SpriteHandler::create_sprite("seashell", LayerType::GROUND_OBJECTS));
    }
    // Spawn the map
    auto loc = sand_tiles[Randomizer::get_random_int(0, static_cast<int>(sand_tiles.size()) - 1)];
    const auto map = Entity();
    registry.interactables.emplace(map);
    registry.items.insert(map, {MAP});
    registry.transforms.emplace(map, vec2(loc), Randomizer::get_random_float(0.f, 360.f));
    registry.proximities.insert(map, {5.f});
    registry.sprites.insert(map, SpriteHandler::create_sprite("map", LayerType::GROUND_OBJECTS));
}

std::string DemoSystem::get_system_name() {
    return "DemoSystem";
}

void DemoSystem::step([[maybe_unused]] float dt) {}
