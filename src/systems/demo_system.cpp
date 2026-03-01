#include "demo_system.hpp"

#include "core/common.hpp"
#include "core/ecs/item_definitions.hpp"
#include "core/ecs/registry.hpp"
#include "core/event.hpp"
#include "core/map.hpp"
#include "core/player.hpp"
#include "core/randomizer.hpp"
#include "puzzle/music_memory_puzzle_system.hpp"
#include "render/layers.hpp"
#include "render/sprite_handler.hpp"
#include "render/utilities.hpp"
#include "systems/physics/physics_system.hpp"
#include "tween/keyframes.hpp"

void DemoSystem::initialize(const int a_priority) {
    spawn();
    tutorial();

    key_listener_id = on_key_pressed.listen(this, &DemoSystem::on_key);

    GameSystem::initialize(a_priority);
}

DemoSystem::~DemoSystem() {
    if (key_listener_id != -1) {
        on_key_pressed.remove(key_listener_id);
        key_listener_id = -1;
    }
}

void DemoSystem::on_key(const int key, int, const int action, int) {
    if (tutorial_complete) {
        return;
    }

    // We care about the first time the key was pressed
    if (action != GLFW_PRESS) {
        return;
    }

    const auto handle_key = [](const Entity& e, bool& pressed, bool player_anchor = false) {
        if (pressed) {
            return;
        }
        // If e doesn't have transform, the tutorial entity hasn't been created yet. Do nothing.
        if (!registry.transforms.has(e)) {
            return;
        }
        pressed = true;
        const auto tween_entity = Entity();
        registry.sprites.insert(tween_entity,
                                SpriteHandler::create_sprite(registry.sprites.get(e), LayerType::EFFECTS));
        const auto& key_transform = registry.transforms.get(e);
        if (player_anchor) {
            registry.transforms.emplace(tween_entity, tween_entity, g_player.entity(), key_transform.position,
                                        key_transform.rotation, key_transform.scale,
                                        registry.transforms.get(g_player.entity()));
        } else {
            registry.transforms.emplace(tween_entity, key_transform.position, key_transform.rotation,
                                        key_transform.scale);
        }
        if (player_anchor) {
            registry.tweens.emplace(tween_entity, true, TweenKeyframes::fade_out(500.f));
        } else {
            registry.tweens.emplace(tween_entity, true, TweenKeyframes::float_and_fade(2000.f, vec2(0.f, 10.f)));
        }
        registry.remove_all_components_of(e);
    };

    switch (key) {
        case GLFW_KEY_W:
            handle_key(w_entity, w_pressed);
            break;
        case GLFW_KEY_S:
            handle_key(s_entity, s_pressed);
            break;
        case GLFW_KEY_A:
            handle_key(a_entity, a_pressed);
            break;
        case GLFW_KEY_D:
            handle_key(d_entity, d_pressed);
            break;
        case GLFW_KEY_Q:
            handle_key(inventory_entity, inventory_opened, true);
            break;
        case GLFW_KEY_C:
            handle_key(crafting_entity, crafting_opened, true);
            break;
        case GLFW_KEY_M:
            if (!g_player.has_items(MAP)) {
                break;
            }
            handle_key(map_entity, map_opened, true);
            break;
        default:
            break;
    }
}

void DemoSystem::tutorial() {
    constexpr vec2 scale{1.5f};
    constexpr float offset = 7.f;
    constexpr vec2 s_pos{GlobalPlayer::WORLD_SPAWN.x - offset * 2, GlobalPlayer::WORLD_SPAWN.y + offset / 2};

    registry.transforms.emplace(w_entity, vec2(s_pos.x, s_pos.y + offset), 0.f, scale);
    auto w_sprite = SpriteHandler::create_sprite("keys_ui/keyboard_letters_symbols", LayerType::GROUND_OBJECTS);
    SpriteHandler::set_channel_of_sprite(w_sprite, 4, 6);
    registry.sprites.emplace(w_entity, w_sprite);

    registry.transforms.emplace(a_entity, vec2(s_pos.x - offset, s_pos.y), 0.f, scale);
    auto a_sprite = SpriteHandler::create_sprite("keys_ui/keyboard_letters_symbols", LayerType::GROUND_OBJECTS);
    SpriteHandler::set_channel_of_sprite(a_sprite, 2, 0);
    registry.sprites.emplace(a_entity, a_sprite);

    registry.transforms.emplace(s_entity, s_pos, 0.f, scale);
    auto s_sprite = SpriteHandler::create_sprite("keys_ui/keyboard_letters_symbols", LayerType::GROUND_OBJECTS);
    SpriteHandler::set_channel_of_sprite(s_sprite, 4, 2);
    registry.sprites.emplace(s_entity, s_sprite);

    registry.transforms.emplace(d_entity, vec2(s_pos.x + offset, s_pos.y), 0.f, scale);
    auto d_sprite = SpriteHandler::create_sprite("keys_ui/keyboard_letters_symbols", LayerType::GROUND_OBJECTS);
    SpriteHandler::set_channel_of_sprite(d_sprite, 2, 3);
    registry.sprites.emplace(d_entity, d_sprite);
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

        auto& [top_left, top_right, bottom_left, bottom_right, block_movement] = registry.aabbs.emplace(tree);

        top_left = vec2(-2.5f, 2.5f);
        top_right = vec2(2.5f, 2.5f);
        bottom_left = vec2(-2.5f, -2.5f);
        bottom_right = vec2(2.5f, -2.5f);
        block_movement = true;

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

    MusicMemoryPuzzleSystem::get_instance()->create_puzzle(vec2(324.f));
}

void DemoSystem::add_player_key_hint(const Entity& entity, const vec2 pos, const int channel, const int frame) {
    if (!registry.transforms.has(entity)) {
        registry.transforms.emplace(entity, entity, g_player.entity(), pos, 0.f, vec2(0.8f),
                                    registry.transforms.get(g_player.entity()));
        Sprite sprite = SpriteHandler::create_sprite("keys_ui/keyboard_letters_symbols", LayerType::EFFECTS);
        SpriteHandler::set_channel_of_sprite(sprite, channel, frame);
        registry.sprites.insert(entity, sprite);
        registry.tweens.emplace(entity, false, TweenKeyframes::slow_pulse(900.f, 1.12, 0.8), true);
    }
}

void DemoSystem::step(float /*dt*/) {
    if (tutorial_complete) {
        return;
    }

    // The tutorial is complete, stop checking events
    if (w_pressed && a_pressed && s_pressed && d_pressed && inventory_opened && crafting_opened && map_opened) {
        tutorial_complete = true;
    }

    // The player has just picked up their first item, prompt them to open their inventory
    if (!inventory_opened && g_player.inventory().used_stacks > 0) {
        add_player_key_hint(inventory_entity, vec2(1.5, 0.5), 4, 0);
    }

    // The player is able to craft, prompt them to open the crafting menu
    if (!crafting_opened && g_player.available_recipe.size() > 0) {
        add_player_key_hint(crafting_entity, vec2(-1.5, 0.5), 2, 2);
    }

    // The player has picked up the map, prompt them to open it
    if (!map_opened && g_player.has_items(MAP)) {
        add_player_key_hint(map_entity, vec2(0.f, 1.5f), 3, 4);
    }
}

std::string DemoSystem::get_system_name() {
    return "DemoSystem";
}
