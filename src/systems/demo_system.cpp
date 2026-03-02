#include "demo_system.hpp"

#include "core/common.hpp"
#include "core/ecs/item_definitions.hpp"
#include "core/ecs/registry.hpp"
#include "core/event.hpp"
#include "core/player.hpp"
#include "core/randomizer.hpp"
#include "core/tiled_map.hpp"
#include "core/world_init.hpp"
#include "GLFW/glfw3.h"
#include "puzzle/music_memory_puzzle_system.hpp"
#include "render/layers.hpp"
#include "render/sprite_handler.hpp"
#include "render/utilities.hpp"
#include "systems/physics/physics_system.hpp"
#include "systems/render_system.hpp"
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
        case GLFW_KEY_F3:
            RenderSystem::get_instance()->toggle_debug_render();
            break;
        default:
            break;
    }
}

void DemoSystem::tutorial() {
    constexpr vec2 scale{1.0f};
    float offset = 7.f + TILE_SIZE / 2;
    vec2 s_pos{g_player.get_world_spawn().x - offset * 2, g_player.get_world_spawn().y + offset / 2};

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
    constexpr float GROUND_ITEM_SCALE = 0.27f;
    constexpr float TREE_SCALE = 8.f;
    constexpr float BUSH_SCALE = 4.f;
    constexpr float PEBBLE_SCALE = 0.5;
    auto grass_tiles = TiledMap::get_instance()->get_valid_tiles("Grass Ground");
    if (grass_tiles.empty()) {
        return;
    }

    // Spawn 100 twigs
    for (int i = 0; i < 100; i++) {
        auto loc = grass_tiles[Randomizer::get_random_int(0, static_cast<int>(grass_tiles.size()) - 1)];
        create_ground_item(TWIG, loc, "twig", 2, TWIG_SCALE);
    }

    // Spawn 100 pebbles
    for (int i = 0; i < 100; i++) {
        auto loc = grass_tiles[Randomizer::get_random_int(0, static_cast<int>(grass_tiles.size()) - 1)];
        create_ground_item(PEBBLE, loc, "pebble", 2, PEBBLE_SCALE);
    }

    // Spawn 50 trees
    for (int i = 0; i < 50; i++) {
        auto loc = grass_tiles[Randomizer::get_random_int(0, static_cast<int>(grass_tiles.size()) - 1)];
        create_resource_node(LOG, loc, TREE_SCALE, 2, 4, 5, "pixel_16_woods/round_tree", "arch_round_tree",
                             TweenKeyframes::rotate_and_fade());
    }

    // spawn 50 bushes
    for (int i = 0; i < 50; i++) {
        auto loc = grass_tiles[Randomizer::get_random_int(0, static_cast<int>(grass_tiles.size()) - 1)];
        const auto tree = Entity();
        registry.transforms.emplace(tree, vec2(loc), 0.f, vec2(BUSH_SCALE));
        registry.sprites.insert(tree, SpriteHandler::create_sprite("pixel_16_woods/bush", LayerType::OBJECTS));
    }

    // Spawn 25 seashells
    auto& sand_tiles = TiledMap::get_instance()->get_all_tiles("Dirt Ground");
    for (int i = 0; i < 25; i++) {
        auto loc = sand_tiles[Randomizer::get_random_int(0, static_cast<int>(sand_tiles.size()) - 1)];
        create_ground_item(SEASHELL, loc, "seashell", 1, SEASHELL_SCALE);
    }
    // Spawn the map
    const auto loc = sand_tiles[Randomizer::get_random_int(0, static_cast<int>(sand_tiles.size()) - 1)];
    create_ground_item(MAP, loc, "map", 1, MAP_SCALE);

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
        add_player_key_hint(inventory_entity, vec2(6.0, 0.5), 4, 0);
    }

    // The player is able to craft, prompt them to open the crafting menu
    if (!crafting_opened && g_player.available_recipe.size() > 0) {
        add_player_key_hint(crafting_entity, vec2(-6.0, 0.5), 2, 2);
    }

    // The player has picked up the map, prompt them to open it
    if (!map_opened && g_player.has_items(MAP)) {
        add_player_key_hint(map_entity, vec2(0, 10), 3, 4);
    }
}

std::string DemoSystem::get_system_name() {
    return "DemoSystem";
}
