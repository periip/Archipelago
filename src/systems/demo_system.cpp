#include "demo_system.hpp"

#include "core/ecs/item_definitions.hpp"
#include "core/ecs/registry.hpp"
#include "core/map.hpp"
#include "core/player.hpp"
#include "core/randomizer.hpp"
#include "render_system.hpp"
#include "systems/creatures/creatures_system.hpp"
#include "systems/phys_system.hpp"

void DemoSystem::initialize(const int a_priority) {
    GameSystem::initialize(a_priority);

    spawn();

    logger = Logger("DemoSystem", LoggerCategory::System);
    logger.info("Successfully initialized DemoSystem");
}

void DemoSystem::init_collision_stationary(Entity e, Motion& m, Texture& t,
                                           CollisionFilter& cf) {
    WorldObject wm = {m.position, t.get_size(), vec2(1.f), 0.f, 0.f};
    registry.world_objects.insert(e, wm);
    PhysSystem::get_instance()->setup_box(e, wm);
    registry.collision_filters.insert(e, cf);
}

void DemoSystem::spawn() {
    auto& grass_tiles = Map::get_instance()->get_all_tiles(TileType::GRASS);

    /*WorldObject wm = {WORLD_SPAWN, t.get_size(), vec2(1.0f), 0.0f, 1.f};
    Movement m = {vec2(0.0f, 0.0f), 0.0f};
    registry.world_objects.insert(_entity, wm);
    registry.movings.insert(_entity, m);
    PhysSystem::get_instance()->setup_box(_entity, wm);
    CollisionFilter& cf = registry.collision_filters.emplace(_entity);
    cf.layer = 1;
    cf.collides_with = {0, 1};*/


    // dictate layer 0 as the layer of all stationary objects for now
    CollisionFilter cf = {0, {1}};

    // Spawn 100 twigs
    for (int i = 0; i < 100; i++) {
        auto loc = grass_tiles[Randomizer::get_random_int(
            0, (int)grass_tiles.size() - 1)];
        const auto twig = Entity();
        registry.interactables.emplace(twig);
        registry.items.insert(twig, {TWIG});
        Motion& m = registry.motions.insert(
            twig, {vec2(loc), Randomizer::get_random_float(0.f, 360.f)});
        Texture& t = registry.textures.emplace(
            twig, RenderSystem::get_instance()->query_texture(
                      std::string("twig") + (i % 2 == 0 ? "" : "_2")));

        init_collision_stationary(twig, m, t, cf);
        
    }
    // Spawn 100 pebbles
    for (int i = 0; i < 100; i++) {
        auto loc = grass_tiles[Randomizer::get_random_int(
            0, (int)grass_tiles.size() - 1)];
        const auto pebble = Entity();
        registry.interactables.emplace(pebble);
        registry.items.insert(pebble, {PEBBLE});
        Motion& m = registry.motions.insert(pebble, {vec2(loc)});
        Texture& t = registry.textures.emplace(
            pebble, RenderSystem::get_instance()->query_texture(
                        std::string("pebble") + (i % 2 == 0 ? "" : "_2")));

        init_collision_stationary(pebble, m, t, cf);
    }
    // Spawn 50 trees
    for (int i = 0; i < 50; i++) {
        auto loc = grass_tiles[Randomizer::get_random_int(
            0, (int)grass_tiles.size() - 1)];
        const auto tree = Entity();
        registry.interactables.emplace(tree, std::vector<ItemType>{WOODEN_AXE});
        registry.items.insert(tree, {LOG});
        Motion& m = registry.motions.insert(tree, {vec2(loc)});
        Texture& t = registry.textures.emplace(
            tree,
            RenderSystem::get_instance()->query_texture(std::string("tree")));
        init_collision_stationary(tree, m, t, cf);
    }
    // Spawn 25 seashells
    auto& sand_tiles = Map::get_instance()->get_all_tiles(TileType::SAND);
    for (int i = 0; i < 25; i++) {
        auto loc = sand_tiles[Randomizer::get_random_int(
            0, (int)sand_tiles.size() - 1)];
        const auto seashell = Entity();
        registry.interactables.emplace(seashell);
        registry.items.insert(seashell, {SEASHELL});
        Motion& m = registry.motions.insert(
            seashell, {vec2(loc), Randomizer::get_random_float(0.f, 360.f)});
        Texture& t = registry.textures.emplace(seashell,
                                  RenderSystem::get_instance()->query_texture(
                                      std::string("seashell")));
        init_collision_stationary(seashell, m, t, cf);
    }
}

std::string DemoSystem::get_system_name() {
    return "DemoSystem";
}

void DemoSystem::step(float dt) {}
