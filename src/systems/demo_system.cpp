#include "demo_system.hpp"

#include <algorithm>

#include "core/common.hpp"
#include "core/ecs/item_definitions.hpp"
#include "core/ecs/registry.hpp"
#include "core/event.hpp"
#include "core/map.hpp"
#include "core/player.hpp"
#include "core/randomizer.hpp"
#include "core/world_init.hpp"
#include "GLFW/glfw3.h"
#include "puzzle/music_memory_puzzle_system.hpp"
#include "render/layers.hpp"
#include "render/sprite_handler.hpp"
#include "render/utilities.hpp"
#include "systems/physics/physics_system.hpp"
#include "systems/render_system.hpp"
#include "tween/keyframes.hpp"

namespace {
constexpr float HOTBAR_SLOT_SPACING = 75.f;
constexpr float HOTBAR_SLOT_MARGIN_Y = 20.f;
constexpr float HOTBAR_HINT_OFFSET_X = 75.f;
constexpr float HOTBAR_HINT_Y = 26.f;
constexpr float HOTBAR_HINT_SCALE = 3.f;
constexpr float HOTBAR_HINT_ANIMATION_MS = 200.f;
}  // namespace

void DemoSystem::initialize(const int a_priority) {
    spawn();
    tutorial();

    key_listener_id = on_key_pressed.listen(this, &DemoSystem::on_key);
    mouse_button_listener_id = on_mouse_button.listen(this, &DemoSystem::on_click);
    scroll_listener_id = ::on_scroll.listen(this, &DemoSystem::on_scroll);

    GameSystem::initialize(a_priority);
}

DemoSystem::~DemoSystem() {
    if (key_listener_id != -1) {
        on_key_pressed.remove(key_listener_id);
        key_listener_id = -1;
    }
    if (mouse_button_listener_id != -1) {
        on_mouse_button.remove(mouse_button_listener_id);
        mouse_button_listener_id = -1;
    }
    if (scroll_listener_id != -1) {
        ::on_scroll.remove(scroll_listener_id);
        scroll_listener_id = -1;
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

void DemoSystem::on_click(const int button, const int action, int) {
    if (tutorial_complete || action != GLFW_PRESS || button != GLFW_MOUSE_BUTTON_LEFT) {
        return;
    }

    if (!axe_crafted || axe_attacked || !g_player.is_holding_item(WOODEN_AXE)) {
        return;
    }

    axe_attacked = true;
    clear_axe_attack_hints(true);
}

void DemoSystem::on_scroll(const double /*xoffset*/, const double yoffset) {
    if (tutorial_complete || yoffset == 0.0) {
        return;
    }
    dismiss_hotbar_scroll_hint(true);
}

void DemoSystem::tutorial() {
    constexpr vec2 scale{1.5f};
    const float offset = 7.f + TILE_SIZE;
    const vec2 s_pos{g_player.get_world_spawn().x + offset * 2, g_player.get_world_spawn().y + offset / 2};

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
    auto grass_tiles = Map::get_instance()->get_valid_tiles("Grass");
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
        create_ground_item(PEBBLE, loc, "pebble", 1, PEBBLE_SCALE);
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
    auto& sand_tiles = Map::get_instance()->get_all_tiles("Beach");
    for (int i = 0; i < 25; i++) {
        auto loc = sand_tiles[Randomizer::get_random_int(0, static_cast<int>(sand_tiles.size()) - 1)];
        create_ground_item(SEASHELL, loc, "seashell", 1, SEASHELL_SCALE);
    }
    // Spawn the map, in the house
    create_ground_item(MAP, map_position, "map", 1, MAP_SCALE);

    MusicMemoryPuzzleSystem::get_instance()->create_puzzle(vec2(1360.f, 1500.f));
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

std::vector<Entity> DemoSystem::find_nearest_trees(const size_t max_trees) const {
    std::vector<std::pair<float, Entity>> tree_distances;
    const vec2 player_position = g_player.transform().position;

    registry.items.for_each([&](const Entity& entity, const Item& item) {
        // Trees are resource nodes that drop logs.
        if (item.type != LOG || !registry.healths.has(entity) || !registry.transforms.has(entity)) {
            return;
        }

        const vec2 tree_position = registry.transforms.get(entity).position;
        tree_distances.emplace_back(distance2(player_position, tree_position), entity);
    });

    std::sort(tree_distances.begin(), tree_distances.end(),
              [](const auto& lhs, const auto& rhs) { return lhs.first < rhs.first; });

    const size_t tree_count = std::min(max_trees, tree_distances.size());
    std::vector<Entity> nearest_trees;
    nearest_trees.reserve(tree_count);
    for (size_t i = 0; i < tree_count; i++) {
        nearest_trees.push_back(tree_distances[i].second);
    }
    return nearest_trees;
}

void DemoSystem::try_spawn_axe_attack_hints() {
    if (axe_attack_hints_spawned || axe_attacked) {
        return;
    }

    const auto nearest_trees = find_nearest_trees(5);
    if (nearest_trees.empty()) {
        return;
    }

    axe_attack_entities.clear();
    for (const Entity& tree : nearest_trees) {
        const vec2 tree_pos = registry.transforms.get(tree).position;
        const float side = sign(g_player.transform().position.x - tree_pos.x);
        const float horizontal_dir = side == 0.f ? 1.f : side;
        const vec2 hint_offset = vec2(-horizontal_dir * TILE_SIZE * 0.5f, TILE_SIZE * 0.2f);

        const Entity hint_entity = Entity();
        registry.transforms.emplace(hint_entity, hint_entity, tree, hint_offset, 0.f, vec2(0.35f),
                                    registry.transforms.get(tree));
        auto sprite = SpriteHandler::create_sprite("keys_ui/mouse_animated", LayerType::EFFECTS);
        SpriteHandler::set_channel_of_sprite(sprite, 1);
        registry.sprites.insert(hint_entity, sprite);
        registry.animates.emplace(hint_entity, 400.f, true);
        axe_attack_entities.push_back(hint_entity);
    }

    axe_attack_hints_spawned = true;
    show_hotbar_scroll_hint();
}

void DemoSystem::clear_axe_attack_hints(const bool with_tween) {
    for (const Entity& hint_entity : axe_attack_entities) {
        if (!registry.transforms.has(hint_entity)) {
            continue;
        }

        if (with_tween && registry.sprites.has(hint_entity)) {
            const auto world_hint_transform = to_transform(to_model_matrix(registry.transforms.get(hint_entity)));
            const auto& hint_sprite = registry.sprites.get(hint_entity);
            const auto tween_entity = Entity();
            registry.sprites.insert(tween_entity,
                                    SpriteHandler::create_sprite(hint_sprite, LayerType::EFFECTS, hint_sprite.anchor));
            registry.transforms.emplace(tween_entity, world_hint_transform.position, world_hint_transform.rotation,
                                        world_hint_transform.scale);
            registry.tweens.emplace(tween_entity, true, TweenKeyframes::float_and_fade(1200.f, vec2(0.f, 8.f)));
        }

        registry.remove_all_components_of(hint_entity);
    }

    axe_attack_entities.clear();
    axe_attack_hints_spawned = false;
}

void DemoSystem::show_hotbar_scroll_hint() {
    if (hotbar_scroll_hint_dismissed || registry.transforms.has(hotbar_scroll_hint_entity)) {
        hotbar_scroll_hint_visible = registry.transforms.has(hotbar_scroll_hint_entity);
        return;
    }

    const int window_width = RenderSystem::get_instance()->get_window_width();
    const float hotbar_center_x = static_cast<float>(window_width) / 2.f;
    constexpr float center_offset = (static_cast<float>(GlobalPlayer::NUM_HOTBAR_SLOTS) - 1.f) / 2.f;
    const float rightmost_slot_x = hotbar_center_x + center_offset * HOTBAR_SLOT_SPACING;
    const vec2 position{rightmost_slot_x + HOTBAR_HINT_OFFSET_X, HOTBAR_SLOT_MARGIN_Y + HOTBAR_HINT_Y};

    auto sprite = SpriteHandler::create_sprite("keys_ui/mouse_animated", LayerType::UI, Anchors::BOTTOM);
    SpriteHandler::set_channel_of_sprite(sprite, 3);
    registry.transforms.emplace(hotbar_scroll_hint_entity, position, 0.f, vec2(HOTBAR_HINT_SCALE));
    registry.sprites.insert(hotbar_scroll_hint_entity, sprite);
    registry.animates.emplace(hotbar_scroll_hint_entity, HOTBAR_HINT_ANIMATION_MS, true);

    hotbar_scroll_hint_visible = true;
}

void DemoSystem::dismiss_hotbar_scroll_hint(const bool with_tween) {
    if (hotbar_scroll_hint_dismissed || !registry.transforms.has(hotbar_scroll_hint_entity)) {
        hotbar_scroll_hint_visible = false;
        return;
    }

    if (with_tween && registry.sprites.has(hotbar_scroll_hint_entity)) {
        const auto& hint_sprite = registry.sprites.get(hotbar_scroll_hint_entity);
        const auto tween_entity = Entity();
        registry.sprites.insert(tween_entity,
                                SpriteHandler::create_sprite(hint_sprite, hint_sprite.layer, hint_sprite.anchor));
        const auto& hint_transform = registry.transforms.get(hotbar_scroll_hint_entity);
        registry.transforms.emplace(tween_entity, hint_transform.position, hint_transform.rotation,
                                    hint_transform.scale);
        registry.tweens.emplace(tween_entity, true, TweenKeyframes::float_and_fade(600.f, vec2(0.f, 6.f)));
    }

    registry.remove_all_components_of(hotbar_scroll_hint_entity);
    hotbar_scroll_hint_visible = false;
    hotbar_scroll_hint_dismissed = true;
}

void DemoSystem::update_hotbar_scroll_hint_position() const {
    if (!registry.transforms.has(hotbar_scroll_hint_entity)) {
        return;
    }

    const int window_width = RenderSystem::get_instance()->get_window_width();
    const float hotbar_center_x = static_cast<float>(window_width) / 2.f;
    const float center_offset = (static_cast<float>(GlobalPlayer::NUM_HOTBAR_SLOTS) - 1.f) / 2.f;
    const float rightmost_slot_x = hotbar_center_x + center_offset * HOTBAR_SLOT_SPACING;
    auto& transform = registry.transforms.get(hotbar_scroll_hint_entity);
    transform.position = vec2(rightmost_slot_x + HOTBAR_HINT_OFFSET_X, HOTBAR_SLOT_MARGIN_Y + HOTBAR_HINT_Y);
}

void DemoSystem::step(float /*dt*/) {
    if (tutorial_complete) {
        return;
    }

    // The tutorial is complete, stop checking events
    if (w_pressed && a_pressed && s_pressed && d_pressed && inventory_opened && crafting_opened && map_opened &&
        axe_attacked) {
        tutorial_complete = true;
        dismiss_hotbar_scroll_hint(true);
    }

    // The player has just picked up their first item, prompt them to open their inventory
    if (!inventory_opened && g_player.inventory().used_stacks > 0) {
        add_player_key_hint(inventory_entity, vec2(8.0, 4.0), 4, 0);
    }

    // The player is able to craft, prompt them to open the crafting menu
    if (!crafting_opened && g_player.available_recipe.size() > 0) {
        add_player_key_hint(crafting_entity, vec2(-8.0, 4.0), 2, 2);
    }

    // The player has picked up the map, prompt them to open it
    if (!map_opened && g_player.has_items(MAP)) {
        add_player_key_hint(map_entity, vec2(0, 14), 3, 4);
    }

    // The player has crafted their first wooden axe, prompt them to attack with M1 (temporary key_w texture).
    if (!axe_crafted && g_player.has_items(WOODEN_AXE)) {
        axe_crafted = true;
    }
    if (axe_crafted && !hotbar_scroll_hint_dismissed && registry.transforms.has(hotbar_scroll_hint_entity)) {
        hotbar_scroll_hint_visible = true;
        update_hotbar_scroll_hint_position();
    } else if (!registry.transforms.has(hotbar_scroll_hint_entity)) {
        hotbar_scroll_hint_visible = false;
    }
    if (axe_attack_hints_spawned && !hotbar_scroll_hint_dismissed &&
        !registry.transforms.has(hotbar_scroll_hint_entity)) {
        show_hotbar_scroll_hint();
    }
    if (!axe_attacked && axe_attack_hints_spawned) {
        bool has_live_hint = false;
        for (const Entity hint_entity : axe_attack_entities) {
            if (registry.transforms.has(hint_entity)) {
                has_live_hint = true;
                break;
            }
        }
        if (!has_live_hint) {
            axe_attack_entities.clear();
            axe_attack_hints_spawned = false;
        }
    }
    if (axe_crafted && !axe_attacked) {
        try_spawn_axe_attack_hints();
    }
}

std::string DemoSystem::get_system_name() {
    return "DemoSystem";
}

void DemoSystem::set_map_position(float x, float y) {
    map_position = {x, y};
}
