#include "demo_system.hpp"

#include "core/common.hpp"
#include "core/ecs/registry.hpp"
#include "core/event.hpp"
#include "core/map.hpp"
#include "core/player.hpp"
#include "core/randomizer.hpp"
#include "core/spawn_point_generator.hpp"
#include "core/world_init.hpp"
#include "GLFW/glfw3.h"
#include "hud_system.hpp"
#include "puzzle/flashlight_puzzle_system.hpp"
#include "puzzle/maze_system.hpp"
#include "puzzle/moon_puzzle_system.hpp"
#include "puzzle/music_memory_puzzle_system.hpp"
#include "render/animation_state_handler.hpp"
#include "render/layers.hpp"
#include "render/sprite_handler.hpp"
#include "systems/physics/physics_system.hpp"
#include "systems/render_system.hpp"
#include "tween/keyframes.hpp"

namespace {
constexpr float HOTBAR_HINT_MARGIN_Y = 20.f;
constexpr float HOTBAR_HINT_OFFSET_X = HotbarLayout::SLOT_SPACING;
constexpr float HOTBAR_HINT_Y = 10.f;
constexpr float HOTBAR_HINT_SCALE = 3.f;
constexpr float HOTBAR_HINT_ANIMATION_MS = 200.f;
constexpr float HOTBAR_KEY_OFFSET_Y = 100.f;
constexpr float HOTBAR_KEY_SCALE = 3.f;
constexpr float MIN_CHEST_SPAWN_DISTANCE = 20000.f;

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
    {TutorialGoalId::OPEN_MAP, {3, 4, {0.0f, 14.0f}}},      {TutorialGoalId::OPEN_NOTE, {3, 5, {0.0f, -14.0f}}}};
}  // namespace

// clang-format on

void DemoSystem::initialize(const int a_priority) {
    for (int i = 0; i < static_cast<int>(TutorialGoalId::COUNT); ++i) {
        Game::get_instance()->tutorial_goals[static_cast<TutorialGoalId>(i)] = {Entity()};
    }

    spawn();
    tutorial();

    key_listener_id = on_key_pressed.listen(this, &DemoSystem::on_key);
    mouse_button_listener_id = on_mouse_button.listen(this, &DemoSystem::on_click);
    scroll_listener_id = ::on_scroll.listen(this, &DemoSystem::on_scroll);
    resize_listener_id = on_resize.listen(this, &DemoSystem::on_window_resize);
    eat_listener_id = on_consume_item.listen(this, &DemoSystem::on_eat);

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
    if (resize_listener_id != -1) {
        on_resize.remove(resize_listener_id);
        resize_listener_id = -1;
    }

    if (eat_listener_id != -1) {
        on_consume_item.remove(eat_listener_id);
        eat_listener_id = -1;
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
        case GLFW_KEY_N:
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
    auto sprite = SpriteHandler::create_sprite(texture_name, LayerType::GROUND_OBJECTS);
    SpriteHandler::set_channel_of_sprite(sprite, def.channel, def.frame);
    registry.sprites.emplace(goal.hint_entity, sprite);
    goal.active = true;
}

void DemoSystem::on_eat(const ItemType& item) {
    if (item == "OLD_MANS_PIE") {
        const vec2& pos = g_player.transform().position;
        setup_world_hint(TutorialGoalId::SPRINT, vec2(pos.x, pos.y - TILE_SIZE * 2));
    }
}

void DemoSystem::on_window_resize(int, int) {
    update_hotbar_hints_position();
}

void DemoSystem::reset() {

    while (registry.resource_nodes.entities.size() > 0) {
        registry.remove_all_components_of(registry.resource_nodes.entities.back());
    }

    while (registry.ground_nodes.entities.size() > 0) {
        registry.remove_all_components_of(registry.ground_nodes.entities.back());
    }

    while (registry.decorations.entities.size() > 0) {
        registry.remove_all_components_of(registry.decorations.entities.back());
    }

    while (registry.npcs.entities.size() > 0) {
        registry.remove_all_components_of(registry.npcs.entities.back());

    }

    // Remove existing tutorial items
    for (int i = 0; i < static_cast<int>(TutorialGoalId::COUNT); ++i) {
        registry.remove_all_components_of(
            Game::get_instance()->tutorial_goals[static_cast<TutorialGoalId>(i)].hint_entity);
    }

    for (int i = 0; i < static_cast<int>(TutorialGoalId::COUNT); ++i) {
        Game::get_instance()->tutorial_goals[static_cast<TutorialGoalId>(i)] = {Entity()};
    }

    spawn();
    tutorial();
}

void DemoSystem::tutorial() {
    const float offset = 7.f + TILE_SIZE;
    const vec2 s_pos{g_player.get_world_spawn().x + offset * 2, g_player.get_world_spawn().y + offset / 2};

    setup_world_hint(TutorialGoalId::MOVE_W, vec2(s_pos.x, s_pos.y + offset));
    setup_world_hint(TutorialGoalId::MOVE_A, vec2(s_pos.x - offset, s_pos.y));
    setup_world_hint(TutorialGoalId::MOVE_S, s_pos);
    setup_world_hint(TutorialGoalId::MOVE_D, vec2(s_pos.x + offset, s_pos.y));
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

    // spawn 50 bushes
    for (int i = 0; i < 50; i++) {
        auto loc = grass_tiles[Randomizer::get_random_int(0, static_cast<int>(grass_tiles.size()) - 1)];
        create_decoration("resources/pixel_16_woods/bush", loc, 1, BUSH_SCALE);
    }

    // desert flora
    const AABB non_aabb = {0.f, 0.f, 0.f, 0.f};

    const std::vector<vec2> flora_tiles =
        SpawnPointGenerator::get_instance()->generate_resource_points("desert_flora", non_aabb, 0.f);
    for (const auto& loc : flora_tiles) {
        create_decoration("resources/desert_flora/desert_flora", loc, 7, BUSH_SCALE);
    }

    // fossil
    // should these be resource nodes?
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

    // boat
    const vec2 boat_pos = vec2(350.f, 3600.f);
    const auto boat = Entity();
    registry.transforms.emplace(boat, boat_pos, 0.f, vec2(16.0f));
    auto sprite = SpriteHandler::create_sprite("ground/boat", LayerType::OBJECTS);
    registry.sprites.insert(boat, sprite);
    registry.saveables.emplace(boat);
    const TriangleMesh& boat_mesh = PhysicsSystem::get_instance()->get_new_coll_mesh("boat", sprite.texture);
    const AABB boat_aabb = PhysicsSystem::generate_aabb_from_mesh(boat_mesh);
    registry.colliders.emplace(boat, boat_aabb);

    for (int i = 0; i < 5; i++) {
        auto loc = valid_sand_tiles[Randomizer::get_random_int(0, static_cast<int>(valid_sand_tiles.size()) - 1)];
        create_chest(loc, {{"SEASHELL", 1, 3, 1.f}});
    }
    // Spawn the map, in the house
    create_ground_item("MAP", map->get_object_location("map"), "map", 1, MAP_SCALE);

    // hourglass
    const vec2 hourglass_pos = vec2(6398.f, 3654.f);
    const auto hourglass = Entity();
    registry.transforms.emplace(hourglass, hourglass_pos, 0.f, vec2(7.f));
    auto& hourglass_sprite =
        registry.sprites.emplace(hourglass, SpriteHandler::create_sprite("ground/hourglass", LayerType::OBJECTS));
    auto& animate = registry.animates.emplace(hourglass);
    AnimationStateHandler::add_animate_item(animate, hourglass_sprite, true, 500.f);
    registry.saveables.emplace(hourglass);
    const TriangleMesh& hourglass_mesh =
        PhysicsSystem::get_instance()->get_new_coll_mesh("hourglass", hourglass_sprite.texture);
    const AABB hourglass_aabb = PhysicsSystem::generate_aabb_from_mesh(hourglass_mesh);
    registry.colliders.emplace(hourglass, hourglass_aabb);

    // Spawn the awake note
    auto awake_note = create_ground_item("NOTE", map->get_object_location("awake_note"), "note", 1, 0.5f);
    registry.note_items.insert(awake_note, {"AWAKE"});
    // Why am I in here again... Can we genuinly move away from DemoSystem?
    create_old_man();
    create_final_chest();
    spawn_fixed_position_objects();
    MusicMemoryPuzzleSystem::get_instance()->create_puzzle(map->get_object_location("music_puzzle"));
    MoonPuzzleSystem::get_instance()->create_puzzle(map->get_object_location("moon_ambush_puzzle"));
    MazeSystem::get_instance()->create_puzzle(map->get_maze("DesertMaze"), std::string("DesertMaze"));
    FlashlightPuzzleSystem::get_instance()->create_puzzle(map->get_object_location("flashlight_puzzle"));
}

std::vector<Entity> DemoSystem::find_nearest_trees(const size_t max_trees) const {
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

void DemoSystem::step(float /*dt*/) {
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
            create_key_hint(goal.hint_entity, g_player.entity(), def.pos, def.channel, def.frame);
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

std::string DemoSystem::get_system_name() {
    return "DemoSystem";
}
