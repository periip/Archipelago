#include "core/ecs/registry.hpp"
#include "core/player.hpp"
#include "core/world_init.hpp"
#include "demo_system.hpp"
#include "render/animation_state_handler.hpp"
#include "systems/hud_system.hpp"
#include "tween/keyframes.hpp"

namespace {
constexpr float HOTBAR_HINT_MARGIN_Y = 20.f;
constexpr float HOTBAR_HINT_OFFSET_X = HotbarLayout::SLOT_SPACING;
constexpr float HOTBAR_HINT_Y = 10.f;
constexpr float HOTBAR_HINT_SCALE = 3.f;
constexpr float HOTBAR_HINT_ANIMATION_MS = 200.f;
constexpr float HOTBAR_KEY_OFFSET_Y = 100.f;
constexpr float HOTBAR_KEY_SCALE = 3.f;

struct KeyHintDef {
    int channel;
    int frame;
    vec2 pos;
    bool extras = false;  // use keyboard_extra.png (special keys)
};

// clang-format off
const std::map<TutorialGoalId, KeyHintDef> KEY_HINTS = {
    // Positioned dynamically in tutorial()
    {TutorialGoalId::MOVE_W, {4, 6, {0.f, 0.f}}},           {TutorialGoalId::MOVE_A, {2, 0, {0.f, 0.f}}},
    {TutorialGoalId::MOVE_S, {4, 2, {0.f, 0.f}}},           {TutorialGoalId::MOVE_D, {2, 3, {0.f, 0.f}}},
    {TutorialGoalId::SPRINT, {1, 0, {0.f, 0.f}, true}},
    // Attached to player, offset relative
    {TutorialGoalId::OPEN_INVENTORY, {4, 0, {8.0f, 4.0f}}}, {TutorialGoalId::OPEN_CRAFTING, {2, 2, {-8.0f, 4.0f}}},
    {TutorialGoalId::OPEN_MAP, {3, 4, {0.0f, 14.0f}}},      {TutorialGoalId::OPEN_NOTE, {0, 0, {0.f, -14.f}, true}}};
// clang-format on

std::vector<Entity> find_nearest_trees(const size_t max_trees) {
    std::vector<std::pair<float, Entity>> tree_distances;
    const vec2 player_position = g_player.transform().position;

    registry.healths.for_each([&](const Entity& entity, const auto&) {
        if (!registry.transforms.has(entity)) {
            return;
        }
        if (!registry.resource_nodes.has(entity)) {
            return;
        }
        if (registry.resource_nodes.get(entity).type != "TREE") {
            return;
        }

        const vec2 pos = registry.transforms.get(entity).position;
        tree_distances.emplace_back(distance2(player_position, pos), entity);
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
}  // namespace

void DemoSystem::on_click(const int button, const int action, int) {
    if (Game::get_instance()->state == Game::State::START_SCREEN ||
        Game::get_instance()->state == Game::State::CUTSCENE || Game::get_instance()->state == Game::State::PAUSED) {
        return;
    }

    if (Game::get_instance()->tutorial_complete) {
        return;
    }

    if (g_player.dead()) {
        return;
    }

    if (action != GLFW_PRESS || button != GLFW_MOUSE_BUTTON_LEFT) {
        return;
    }

    if (!Game::get_instance()->axe_chopped_log || !Game::get_instance()->axe_crafted ||
        !g_player.is_holding_item("WOODEN_AXE") ||
        Game::get_instance()->tutorial_goals[TutorialGoalId::ATTACK].completed) {
        return;
    }

    // need to at least chop the log once to mark this as complete
    complete_goal(TutorialGoalId::ATTACK, {});  // No specific hint entity for ATTACK, it clears axe_attack_entities
    clear_axe_attack_hints(true);
}

void DemoSystem::on_scroll(const double /*xoffset*/, const double yoffset) {
    if (g_player.dead()) {
        return;
    }

    if (yoffset == 0.0) {
        return;
    }

    if (Game::get_instance()->tutorial_complete ||
        Game::get_instance()->tutorial_goals[TutorialGoalId::SCROLL_HOTBAR].completed ||
        !Game::get_instance()->axe_crafted || !g_player.is_holding_item("WOODEN_AXE")) {
        return;
    }

    complete_goal(TutorialGoalId::SCROLL_HOTBAR, TweenKeyframes::float_and_fade(600.f, vec2(0.f, 6.f)));
    Game::get_instance()->hotbar_scroll_hint_dismissed = true;
}

void DemoSystem::on_window_resize(int, int) {
    update_hotbar_hints_position();
}

void DemoSystem::setup_world_hint(TutorialGoalId id, vec2 pos) {
    auto& goal = Game::get_instance()->tutorial_goals[id];
    // Check for completion here so this function can be called when loading a save.
    if (goal.completed) {
        return;
    }
    const auto& def = KEY_HINTS.at(id);
    // WASD hints are in world space (GROUND_OBJECTS)
    const vec2 scale = def.extras ? vec2(2.5f) : vec2(1.5f);
    registry.transforms.emplace(goal.hint_entity, pos, 0.f, scale);
    const char* texture_name = def.extras ? "keys_ui/keyboard_extra" : "keys_ui/keyboard_letters_symbols";
    auto sprite = SpriteHandler::create_sprite(texture_name, LayerType::OBJECTS_HUD);
    SpriteHandler::set_channel_of_sprite(sprite, def.channel, def.frame);
    registry.sprites.emplace(goal.hint_entity, sprite);
    goal.active = true;
}

void DemoSystem::tutorial() {
    const float offset = 7.f + TILE_SIZE;
    const vec2 s_pos{g_player.get_world_spawn().x + offset * 2, g_player.get_world_spawn().y + offset / 2};

    setup_world_hint(TutorialGoalId::MOVE_W, vec2(s_pos.x, s_pos.y + offset));
    setup_world_hint(TutorialGoalId::MOVE_A, vec2(s_pos.x - offset, s_pos.y));
    setup_world_hint(TutorialGoalId::MOVE_S, s_pos);
    setup_world_hint(TutorialGoalId::MOVE_D, vec2(s_pos.x + offset, s_pos.y));
}

void DemoSystem::step_tutorial() {
    if (Game::get_instance()->tutorial_complete) {
        return;
    }

    // Check overall completion
    bool all_goals_met = true;
    for (int i = 0; i < static_cast<int>(TutorialGoalId::COUNT); ++i) {
        if (!Game::get_instance()->tutorial_goals[static_cast<TutorialGoalId>(i)].completed) {
            all_goals_met = false;
            break;
        }
    }
    if (all_goals_met) {
        Game::get_instance()->tutorial_complete = true;
        return;
    }

    if (g_player.has_consumable()) {
        enable_consumable_hint();
    }

    if (!Game::get_instance()->tutorial_goals[TutorialGoalId::CONSUMABLE].completed &&
        Game::get_instance()->consumed_item) {
        clear_consumable_hint();
    }

    auto try_activate_key_hint = [&](TutorialGoalId id, bool condition) {
        auto& goal = Game::get_instance()->tutorial_goals[id];
        if (!goal.active && !goal.completed && condition) {
            const auto& def = KEY_HINTS.at(id);
            create_key_hint(goal.hint_entity, g_player.entity(), def.pos, def.channel, def.frame, 0.8f,
                            LayerType::OBJECTS_HUD, def.extras);
            goal.active = true;
        }
    };

    try_activate_key_hint(TutorialGoalId::OPEN_INVENTORY, g_player.inventory().used_stacks > 0);
    try_activate_key_hint(TutorialGoalId::OPEN_CRAFTING, g_player.available_recipe.size() > 0);
    try_activate_key_hint(TutorialGoalId::OPEN_NOTE, !g_player.collected_notes.empty());
    try_activate_key_hint(TutorialGoalId::OPEN_MAP, g_player.has_items("MAP"));

    if (!Game::get_instance()->axe_crafted && g_player.has_items("WOODEN_AXE")) {
        Game::get_instance()->axe_crafted = true;
    }

    if (Game::get_instance()->axe_crafted) {
        // Try spawn trees attack hints
        if (!Game::get_instance()->tutorial_goals[TutorialGoalId::ATTACK].completed) {
            try_spawn_axe_attack_hints();
        }

        // Handle scroll hint
        auto& scroll_goal = Game::get_instance()->tutorial_goals[TutorialGoalId::SCROLL_HOTBAR];
        if (!scroll_goal.completed && !scroll_goal.active &&
            (Game::get_instance()->axe_attack_hints_spawned || !Game::get_instance()->hotbar_scroll_hint_dismissed)) {
            scroll_goal.active = true;
            auto& sprite = registry.sprites.emplace(
                scroll_goal.hint_entity,
                SpriteHandler::create_sprite("keys_ui/mouse_animated", LayerType::UI, Anchors::BOTTOM));
            SpriteHandler::set_channel_of_sprite(sprite, 3);
            auto& animate = registry.animates.emplace(scroll_goal.hint_entity);
            AnimationStateHandler::add_animate_item(animate, sprite, true, HOTBAR_HINT_ANIMATION_MS);
            // Position will be set by update_hotbar_hints_position
            registry.transforms.emplace(scroll_goal.hint_entity, vec2(0.f), 0.f, vec2(HOTBAR_HINT_SCALE));
        }

        // Handle Key Hints
        for (int i = 0; i < g_player.num_hotbar_slots; ++i) {
            auto& goal = Game::get_instance()->tutorial_goals[key_goals[i]];
            if (!goal.completed && !goal.active &&
                (Game::get_instance()->axe_attack_hints_spawned ||
                 !Game::get_instance()->hotbar_scroll_hint_dismissed)) {
                goal.active = true;
                auto sprite = SpriteHandler::create_sprite("keys_ui/keyboard_letters_symbols", LayerType::UI);
                SpriteHandler::set_channel_of_sprite(sprite, 14, i);
                registry.sprites.insert(goal.hint_entity, sprite);
                // Position will be set by update_hotbar_hints_position
                registry.transforms.emplace(goal.hint_entity, vec2(0.f), 0.f, vec2(HOTBAR_KEY_SCALE));
                registry.tweens.emplace(goal.hint_entity, false, TweenKeyframes::bounce(400.f, vec2(0.f, 1.5f)), true);
            }
        }

        update_hotbar_hints_position();
    }

    // Bug fix/Cleanup: if attack hints are gone but goal not completed, reset
    if (Game::get_instance()->axe_attack_hints_spawned) {
        bool has_live_hint = false;
        for (const Entity& hint_entity : axe_attack_entities) {
            if (registry.transforms.has(hint_entity)) {
                has_live_hint = true;
                break;
            }
        }
        if (!has_live_hint) {
            axe_attack_entities.clear();
            Game::get_instance()->axe_attack_hints_spawned = false;
            Game::get_instance()->tutorial_goals[TutorialGoalId::ATTACK].active = false;
        }
    }
}

void DemoSystem::complete_goal(TutorialGoalId id, const std::vector<Keyframe>& frames) {
    auto& goal = Game::get_instance()->tutorial_goals[id];
    if (goal.completed || !goal.active) {
        return;
    }

    goal.completed = true;
    if (registry.transforms.has(goal.hint_entity)) {
        const bool keep_parent = (id == TutorialGoalId::OPEN_INVENTORY || id == TutorialGoalId::OPEN_CRAFTING ||
                                  id == TutorialGoalId::OPEN_MAP || id == TutorialGoalId::OPEN_NOTE);
        finish_hint(goal.hint_entity, frames, keep_parent);
    }
    goal.active = false;
}

void DemoSystem::on_key(const int key, int, const int action, int) {
    if (Game::get_instance()->state != Game::State::PLAYING) {
        return;
    }

    if (Game::get_instance()->state == Game::State::CUTSCENE) {
        return;
    }
    if (g_player.dead() || Game::get_instance()->tutorial_complete || action != GLFW_PRESS) {
        return;
    }

    switch (key) {
        case GLFW_KEY_W:
            complete_goal(TutorialGoalId::MOVE_W, TweenKeyframes::float_and_fade(2000.f, vec2(0.f, 10.f)));
            break;
        case GLFW_KEY_S:
            complete_goal(TutorialGoalId::MOVE_S, TweenKeyframes::float_and_fade(2000.f, vec2(0.f, 10.f)));
            break;
        case GLFW_KEY_A:
            complete_goal(TutorialGoalId::MOVE_A, TweenKeyframes::float_and_fade(2000.f, vec2(0.f, 10.f)));
            break;
        case GLFW_KEY_D:
            complete_goal(TutorialGoalId::MOVE_D, TweenKeyframes::float_and_fade(2000.f, vec2(0.f, 10.f)));
            break;
        case GLFW_KEY_LEFT_SHIFT:
            complete_goal(TutorialGoalId::SPRINT, TweenKeyframes::float_and_fade(2000.f, vec2(0.f, 10.f)));
            break;
        case GLFW_KEY_Q:
            complete_goal(TutorialGoalId::OPEN_INVENTORY, TweenKeyframes::fade_out(500.f));
            break;
        case GLFW_KEY_C:
            complete_goal(TutorialGoalId::OPEN_CRAFTING, TweenKeyframes::fade_out(500.f));
            break;
        case GLFW_KEY_M:
            if (g_player.has_items("MAP")) {
                complete_goal(TutorialGoalId::OPEN_MAP, TweenKeyframes::fade_out(500.f));
            }
            break;
        case GLFW_KEY_TAB:
            if (!g_player.collected_notes.empty()) {
                complete_goal(TutorialGoalId::OPEN_NOTE, TweenKeyframes::fade_out(500.f));
            }
            break;
        case GLFW_KEY_1:
            complete_goal(TutorialGoalId::HOTBAR_1, TweenKeyframes::float_and_fade(600.f, vec2(0.f, 6.f)));
            break;
        case GLFW_KEY_2:
            complete_goal(TutorialGoalId::HOTBAR_2, TweenKeyframes::float_and_fade(600.f, vec2(0.f, 6.f)));
            break;
        case GLFW_KEY_3:
            complete_goal(TutorialGoalId::HOTBAR_3, TweenKeyframes::float_and_fade(600.f, vec2(0.f, 6.f)));
            break;
        case GLFW_KEY_4:
            complete_goal(TutorialGoalId::HOTBAR_4, TweenKeyframes::float_and_fade(600.f, vec2(0.f, 6.f)));
            break;
        case GLFW_KEY_5:
            complete_goal(TutorialGoalId::HOTBAR_5, TweenKeyframes::float_and_fade(600.f, vec2(0.f, 6.f)));
            break;
        case GLFW_KEY_6:
            complete_goal(TutorialGoalId::HOTBAR_6, TweenKeyframes::float_and_fade(600.f, vec2(0.f, 6.f)));
            break;

        default:
            break;
    }
}

void DemoSystem::on_eat(const ItemType& item) {
    if (item == "OLD_MANS_PIE") {
        const vec2& pos = g_player.transform().position;
        setup_world_hint(TutorialGoalId::SPRINT, vec2(pos.x, pos.y - TILE_SIZE * 2));
    }
}

void DemoSystem::try_spawn_axe_attack_hints() {
    if (Game::get_instance()->axe_attack_hints_spawned ||
        Game::get_instance()->tutorial_goals[TutorialGoalId::ATTACK].completed) {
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
        create_mouse_hint(hint_entity, tree, hint_offset, 1);
        axe_attack_entities.push_back(hint_entity);
    }

    Game::get_instance()->axe_attack_hints_spawned = true;
    Game::get_instance()->tutorial_goals[TutorialGoalId::ATTACK].active = true;
}

void DemoSystem::clear_axe_attack_hints(const bool with_tween) {
    for (const Entity& hint_entity : axe_attack_entities) {
        if (!registry.transforms.has(hint_entity)) {
            continue;
        }

        if (with_tween) {
            finish_hint(hint_entity, TweenKeyframes::float_and_fade(1200.f, vec2(0.f, 8.f)));
        } else {
            registry.remove_all_components_of(hint_entity);
        }
    }

    axe_attack_entities.clear();
    Game::get_instance()->axe_attack_hints_spawned = false;
    Game::get_instance()->tutorial_goals[TutorialGoalId::ATTACK].active = false;
}

void DemoSystem::enable_consumable_hint() {
    auto& goal = Game::get_instance()->tutorial_goals.at(TutorialGoalId::CONSUMABLE);
    const Vitals& vitals = g_player.vitals();
    if (goal.completed || goal.active ||
        (vitals.hunger == GlobalPlayer::MAX_HUNGER && vitals.thirst == GlobalPlayer::MAX_THIRST)) {
        return;
    }

    goal.active = true;
    // Pulsing yellow color
    registry.tweens.emplace(
        goal.hint_entity, false,
        TweenKeyframes::colour_pulse(1000, vec4(0.239f, 0.165f, 0.0f, 1.0f), vec4(0.478f, 0.322f, 0.0f, 1.0f)), true);
}

void DemoSystem::clear_consumable_hint() {
    auto& consumable_hint = Game::get_instance()->tutorial_goals.at(TutorialGoalId::CONSUMABLE);
    // No tween since it's inside inventory
    complete_goal(TutorialGoalId::CONSUMABLE, {});
    registry.tweens.remove(consumable_hint.hint_entity);
    Game::get_instance()->consumed_item = false;
}

void DemoSystem::update_hotbar_hints_position() const {
    const int window_width = RenderSystem::get_instance()->get_window_width();
    const float hotbar_center_x = static_cast<float>(window_width) / 2.f;
    const float center_offset = (static_cast<float>(g_player.num_hotbar_slots) - 1.f) / 2.f;

    // Update Scroll Hint
    const auto& scroll_goal = Game::get_instance()->tutorial_goals.at(TutorialGoalId::SCROLL_HOTBAR);
    if (registry.transforms.has(scroll_goal.hint_entity)) {
        const float rightmost_slot_x = hotbar_center_x + center_offset * HotbarLayout::SLOT_SPACING;
        auto& transform = registry.transforms.get(scroll_goal.hint_entity);
        transform.position = vec2(rightmost_slot_x + HOTBAR_HINT_OFFSET_X, HOTBAR_HINT_MARGIN_Y + HOTBAR_HINT_Y);
    }

    // Update Key hints
    for (int i = 0; i < g_player.num_hotbar_slots; ++i) {
        const auto& goal = Game::get_instance()->tutorial_goals.at(key_goals[i]);
        if (registry.transforms.has(goal.hint_entity)) {
            const float x = hotbar_center_x + (static_cast<float>(i) - center_offset) * HotbarLayout::SLOT_SPACING;
            auto& transform = registry.transforms.get(goal.hint_entity);
            transform.position = vec2(x, HOTBAR_HINT_MARGIN_Y + HOTBAR_KEY_OFFSET_Y);
        }
    }
}
