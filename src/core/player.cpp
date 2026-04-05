#include "player.hpp"

#include <set>

#include "ecs/item_definitions.hpp"
#include "ecs/registry.hpp"
#include "logger.hpp"
#include "map.hpp"
#include "render/animation_state_handler.hpp"
#include "render/layers.hpp"
#include "render/sprite_handler.hpp"
#include "sound_engine.hpp"
#include "systems/notification_system.hpp"
#include "systems/physics/physics_system.hpp"
#include "systems/player_control_system.hpp"
#include "systems/puzzle/flashlight_puzzle_system.hpp"
#include "systems/puzzle/maze_system.hpp"
#include "systems/puzzle/moon_puzzle_system.hpp"
#include "systems/puzzle/music_memory_puzzle_system.hpp"
#include "tween/keyframes.hpp"
#include "utilities.hpp"
#include "world_init.hpp"

using glm::mat4;
using glm::ortho;

void GlobalPlayer::initialize() {
    _entity = Entity();

    // this maintains +/-128 pixel wide and +/-90
    const float ASPECT_RATIO = 1024.f / 720.f;
    _vfov = _FOV / ASPECT_RATIO;

    is_in_region = {};

    Inventory inv;
    inv.max_stacks = INVENTORY_SIZE;
    inv.used_stacks = 0;
    registry.inventories.insert(_entity, inv);
    // increase scale to make mesh hitbox more visible
    registry.transforms.emplace(_entity, world_spawn, 0.f, vec2(1.f));
    registry.motions.emplace(_entity, vec2(0.f));

    Sprite& sp = registry.sprites.insert(_entity, SpriteHandler::create_sprite(idle_path, LayerType::OBJECTS));

    Animate& animate = registry.animates.emplace(_entity);
    AnimationStateHandler::add_animate_item(animate, sp, true, 100.f);

    // enable the line below to render mesh to screen
    registry.debug_meshes.emplace(_entity);

    const TriangleMesh player_tm = PhysicsSystem::get_instance()->get_new_coll_mesh("character_forward", sp.texture);
    const TriangleMesh tm_walk =
        PhysicsSystem::get_instance()->get_new_coll_mesh("character_forward_nohead", sp.texture);

    const AABB b = PhysicsSystem::generate_aabb_from_mesh(player_tm);

    std::unordered_map<CollisionType, TriangleMesh> mesh_bounds = {};
    mesh_bounds[CollisionType::MOVEMENT] = tm_walk;
    mesh_bounds[CollisionType::ATTACK] = player_tm;

    const Collider col = {b, mesh_bounds};
    registry.colliders.insert(_entity, col);

    // When the game starts, the player has reduced hp
    registry.healths.emplace(_entity, STARTING_HP, MAX_HP);
    registry.vitals.emplace(_entity, STARTING_HUNGER, 30.f * 1000.f, STARTING_THIRST, 45.f * 1000.f);

    registry.footsteps.emplace(_entity, "player/grass", 333.f, 0.3f);
    registry.saveables.emplace(_entity);
    ParticleGeneratorGroup& group = registry.particle_generator_groups.get_or_emplace(_entity);
    ParticleSpawnParams params;
    params.offset_forward = 5.f;
    params.offset_lateral_range = 5.f;

    // Offset particle spawn to bottom of player AABB
    const float min_y = std::min({b.top_left.y, b.top_right.y, b.bottom_left.y, b.bottom_right.y});
    params.spawn_offset = vec2(0.f, min_y * registry.transforms.get(_entity).scale.y);
    group.generators.emplace_back("FOOTSTEP_DUST", params, false);

    world_spawn = Map::get_instance()->get_object_location("starting_point");
    respawn_loc = Map::get_instance()->get_object_location("respawn_spot");
    logger.info("Starting point found at (%f, %f)", world_spawn.x, world_spawn.y);
    logger = Logger("GlobalPlayer", LoggerCategory::Core);
    logger.info("Player initialized");
}

void GlobalPlayer::on_death() {
    if (is_dead) {
        return;
    }
    SoundEngine::get_instance()->stop_music();  // stop ambush music if playing
    MainPuzzleSystem::get_instance()->reset();
    Map* map = Map::get_instance();
    MusicMemoryPuzzleSystem::get_instance()->create_puzzle(map->get_object_location("music_puzzle"));
    MoonPuzzleSystem::get_instance()->create_puzzle(map->get_object_location("moon_ambush_puzzle"));
    FlashlightPuzzleSystem::get_instance()->create_puzzle(map->get_object_location("flashlight_puzzle"));
    MazeSystem::get_instance()->create_puzzle(Map::get_instance()->get_maze("DesertMaze"), std::string("DesertMaze"));
    while (registry.objective_targets.entities.size() > 0) {
        registry.remove_all_components_of(registry.objective_targets.entities.back());
    }
    is_dead = true;
    logger.info("Player has died.");
    death_elapsed_ms = 0.f;
    attack_cooldown_ms = 0.f;

    health() = 0.f;
    motion().velocity = vec2(0.f);

    if (registry.sprites.has(_entity)) {
        auto& sprite = registry.sprites.get(_entity);
        if (registry.animates.has(_entity)) {
            registry.animates.remove(_entity);
        }
        auto& animate = registry.animates.emplace(_entity);
        AnimationStateHandler::add_animate_item(animate, sprite, get_death_path(), false, 250.f, 0, 0, false);
    }

    const vec2 death_pos = transform().position;
    auto items = inventory().items;
    for (auto& item : items) {
        const ItemType& type = item.first;
        if (item_definitions[type].is_equipable || item_definitions[type].is_important) {
            continue;
        }

        const std::string texture_id = to_snake_case(std::string(item_definitions[type].clean_name));
        for (int i = 0; i < item.second; i++) {
            const float rand = Randomizer::get_random_float(0.f, 1.f);
            // 30% chance to drop the item
            if (rand <= 0.3f) {
                // Scatter with collision check
                const vec2 scatter_pos = find_scatter_position(death_pos, TILE_SIZE * 0.5f, TILE_SIZE * 0.5f);
                // make the dropped on ground item texture smaller: 0.7
                create_ground_item(type, scatter_pos, texture_id, 1.0, 0.7f);
                remove_items(item.first, 1);
            }
        }
    }

    // Reset all player attacked components
    registry.player_attackeds.clear();

    NotificationSystem::get_instance()->create_notification("You have died");
}

void GlobalPlayer::respawn() {
    transform().position = respawn_loc;

    if (!Game::get_instance()->tutorial_goals[TutorialGoalId::RESTORE_STRENGTH].completed) {
        // If the player hasn't completed the restore strength tutorial goal, respawning only restores them to starting
        // hp and vitals, this is to encourage completeing the goal instead of just wandering off
        health() = {STARTING_HP, MAX_HP};
        vitals() = {STARTING_HUNGER, STARTING_THIRST};
    } else {
        health() = {MAX_HP, MAX_HP};
        vitals() = {MAX_HUNGER, MAX_THIRST};
    }
    motion().velocity = vec2(0.f);
    attack_cooldown_ms = 0.f;

    is_dead = false;
    death_elapsed_ms = 0.f;

    if (registry.sprites.has(_entity)) {
        if (registry.animates.has(_entity)) {
            registry.animates.remove(_entity);
        }
        auto& animate = registry.animates.emplace(_entity);
        auto& sprite = registry.sprites.get(_entity);
        AnimationStateHandler::add_animate_item(animate, sprite, "character/character_orange", true, 100.f, 0, -1);
    }
}

bool GlobalPlayer::dead() const {
    return is_dead;
}

void GlobalPlayer::tick_death(const float dt) {
    if (!is_dead) {
        return;
    }
    death_elapsed_ms += dt;
}

bool GlobalPlayer::in_region(const std::string& region_name) const {
    if (is_in_region.find(region_name) == is_in_region.end()) {
        return false;
    }
    return is_in_region.at(region_name);
}

bool GlobalPlayer::can_respawn() const {
    return is_dead && death_elapsed_ms >= death_respawn_delay_ms;
}

void GlobalPlayer::set_death_respawn_delay_ms(const float delay_ms) {
    death_respawn_delay_ms = max(1.f, delay_ms);
}

float GlobalPlayer::get_death_elapsed_ms() const {
    return death_elapsed_ms;
}

float GlobalPlayer::get_death_respawn_delay_ms() const {
    return death_respawn_delay_ms;
}

Entity GlobalPlayer::entity() {
    return _entity;
}

float GlobalPlayer::fov() const {
    return _FOV;
}

Transform& GlobalPlayer::transform() const {
    return registry.transforms.get(_entity);
}

Motion& GlobalPlayer::motion() const {
    return registry.motions.get(_entity);
}

Sprite& GlobalPlayer::sprite() const {
    return registry.sprites.get(_entity);
}

AABB& GlobalPlayer::bounding_box() const {
    return registry.colliders.get(_entity).box;
}

Health& GlobalPlayer::health() const {
    return registry.healths.get(_entity);
}

Vitals& GlobalPlayer::vitals() const {
    return registry.vitals.get(_entity);
}

mat3 GlobalPlayer::get_view_matrix() {
    // Get player position
    auto& self_transform = transform();
    return {{1.f, 0.f, 0.f}, {0.f, 1.f, 0.f}, {-self_transform.position, 1.f}};
}

mat4 GlobalPlayer::get_projection_matrix(float aspect_ratio) {
    const float safe_aspect_ratio = aspect_ratio > 0.f ? aspect_ratio : 1.f;
    const float clamped_aspect_ratio =
        safe_aspect_ratio > MAX_CAMERA_ASPECT_RATIO ? MAX_CAMERA_ASPECT_RATIO : safe_aspect_ratio;
    const float half_vertical = _vfov / 2.f;
    const float half_horizontal = half_vertical * clamped_aspect_ratio;

    // Hor+ impl, keep vertical aspect ratio fixed and let width change
    return ortho(-half_horizontal, half_horizontal, -half_vertical, half_vertical, static_cast<float>(-1e4),
                 static_cast<float>(1e4));
}

Inventory& GlobalPlayer::inventory() const {
    return registry.inventories.get(_entity);
}

bool GlobalPlayer::can_craft(const ItemType& type) const {
    const auto& inventory = g_player.inventory();
    const auto& inventory_items = inventory.items;
    const auto& recipe = item_definitions.at(type).recipe;

    // This item isn't craftable
    if (recipe.empty()) {
        return false;
    }

    // Does the player have space to store the crafted item?
    bool has_space = inventory.used_stacks < inventory.max_stacks;

    for (const auto& [required_type, required_amount] : recipe) {
        const auto& inventory_it = inventory_items.find(required_type);
        const int current_amount = inventory_it == inventory_items.end() ? 0 : inventory_it->second;

        if (current_amount < required_amount) {
            return false;
        }

        if (current_amount == required_amount) {
            // The player will be using an entire stack to craft this so we can
            // replace That item with the new one
            has_space = true;
        }
    }

    return has_space;
}

bool GlobalPlayer::craft_item(const ItemType& type) {
    // If this check passes the player can craft the item
    // This is why we log errors below and make dangerous assumptions about
    // Removing items
    // Technically this is also called by the crafting UI before the button
    // appears, and we are single threaded So it doesn't need to be called here
    // too, but if we ever want to multithread it would need to And it's
    // probably safer to just have it here too.
    if (!can_craft(type)) {
        return false;
    }

    const ItemDefinition& item = item_definitions.at(type);

    auto& inventory_items = g_player.inventory().items;

    for (const auto& [required_type, required_amount] : item.recipe) {
        const auto& inventory_it = inventory_items.find(required_type);
        if (inventory_it == inventory_items.end()) {
            logger.error("An item required to craft was not found.");
            return false;
        }
        if (!remove_items(required_type, required_amount)) {
            logger.error("Removing items during a craft failed!");
            return false;
        }
    }

    if (!add_items(type, 1)) {
        logger.error("Adding items during a craft failed!");
    }

    NotificationSystem::create_notification("Crafted " + std::string(item.clean_name),
                                            to_snake_case(std::string(item.clean_name)));
    return true;
}

bool GlobalPlayer::remove_items(const ItemType& type, const int amount) const {
    auto& inventory = g_player.inventory();
    auto& inventory_items = inventory.items;

    // Sanity checks, can we actually remove these items?
    if (inventory_items.find(type) == inventory_items.end()) {
        return false;
    }
    const int current_amount = inventory_items.find(type)->second;
    if (current_amount < amount) {
        return false;
    }

    // Remove the items from the inventory
    inventory_items[type] -= amount;

    // We have emptied the stack so remove it from the inventory
    if (inventory_items[type] == 0) {
        inventory_items.erase(type);
        inventory.used_stacks--;
    }

    return true;
}

bool GlobalPlayer::add_items(const ItemType& type, int amount) {
    // add this item to the has_seen set for the crafting flow no matter the player can or cannot pick it up
    if (!has_seen.count(type)) {
        has_seen.emplace(type);
        // check if we need to update available recipe after finding this item
        for (const auto& [item, definition] : item_definitions) {
            if (definition.recipe.empty() || available_recipe.count(item)) {
                continue;
            }

            const bool visited = std::any_of(definition.recipe.begin(), definition.recipe.end(),
                                             [&](const auto& entry) { return has_seen.count(entry.first); });
            if (visited) {
                available_recipe.emplace(item);
                NotificationSystem::create_notification(
                    "New crafting recipe available: " + std::string(definition.clean_name),
                    to_snake_case(std::string(definition.clean_name)));
            }
        }
    }

    auto& inventory = g_player.inventory();

    const ItemDefinition& item = item_definitions.at(type);
    auto& inventory_items = inventory.items;

    if (inventory_items.find(type) != inventory_items.end()) {
        // The player already has a stack of this item
        if (inventory_items[type] + amount <= item.max_stack) {
            inventory_items[type] += amount;
            return true;
        }
        NotificationSystem::create_notification(std::string(item.clean_name) + " is at max stack!",
                                                to_snake_case(std::string(item.clean_name)));
    } else {
        if (inventory.used_stacks < inventory.max_stacks) {
            if (amount <= item.max_stack) {
                // Add this item to the players inventory
                inventory_items[type] = amount;
                inventory.used_stacks += 1;
            }

            if (item.is_equipable) {
                // add this item to the player's hotbar
                const bool already_in_slots =
                    std::find(equipable_slots.begin(), equipable_slots.end(), type) != equipable_slots.end();
                if (!already_in_slots && static_cast<int>(equipable_slots.size()) < MAX_HOTBAR_SLOTS) {
                    equipable_slots.push_back(type);
                }

                // Instantly equipped if player has an open hotbar slot
                const bool already_in_equipped =
                    std::find(equipped_items.begin(), equipped_items.end(), type) != equipped_items.end();
                if (!already_in_equipped && static_cast<int>(equipped_items.size()) < g_player.num_hotbar_slots) {
                    equipped_items.push_back(type);
                }
            }
            return true;
        }
        // Inventory is full (no free stacks)
        NotificationSystem::create_notification("Inventory is full!", to_snake_case(std::string(item.clean_name)));
    }

    // The item couldn't be added
    logger.info("%d, %.*s could not be added to the players inventory.", amount, item.clean_name.size(),
                item.clean_name.data());
    return false;
}

bool GlobalPlayer::has_items(const ItemType& type) const {
    const auto& items = g_player.inventory().items;

    return items.find(type) != items.end();
}

bool GlobalPlayer::has_consumable() const {
    const auto& items = g_player.inventory().items;

    for (const auto& item : items) {
        if (item_definitions.at(item.first).is_consumable) {
            return true;
        }
    }
    return false;
}

bool GlobalPlayer::consume_item(const ItemType& type) {
    if (!has_items(type)) {
        return false;
    }
    const auto& def = item_definitions.at(type);
    if (!def.is_consumable) {
        return false;
    }

    // Apply effects
    auto& v = vitals();

    // do not comsume if full or not thirsty
    const bool hunger_full = def.consume_config.hunger > 0 && v.hunger >= MAX_HUNGER;
    const bool thirst_full = def.consume_config.thirst > 0 && v.thirst >= MAX_THIRST;

    const bool gives_hunger = def.consume_config.hunger > 0;
    const bool gives_thirst = def.consume_config.thirst > 0;

    if (hunger_full && (!gives_thirst || thirst_full)) {
        return false;
    }
    if (thirst_full && (!gives_hunger || hunger_full)) {
        return false;
    }

    if (v.hunger >= 0) {
        v.hunger = std::min(GlobalPlayer::MAX_HUNGER, v.hunger + def.consume_config.hunger);
    }
    if (v.thirst >= 0) {
        v.thirst = std::min(GlobalPlayer::MAX_THIRST, v.thirst + def.consume_config.thirst);
    }
    auto& h = health();
    h.hp = std::min(GlobalPlayer::MAX_HP, h.hp + def.consume_config.hp);

    // If the item has a hunger play the eat sound, otherwise assume its a drink of some sort (water/potion)
    if (def.consume_config.hunger > 0) {
        SoundEngine::get_instance()->play_sound("misc/eat", 0.5f);
    } else if (def.consume_config.thirst > 0 || def.consume_config.hp > 0) {
        SoundEngine::get_instance()->play_sound("misc/drink", 0.5f);
    }

    if (type == "OLD_MANS_PIE") {
        Game::get_instance()->tutorial_goals[TutorialGoalId::RESTORE_STRENGTH].completed = true;
    }

    Game::get_instance()->consumed_item = true;

    logger.info("Consumed %s", def.clean_name.data());
    on_consume_item.dispatch(type);
    return remove_items(type, 1);
}

bool GlobalPlayer::equip_item(const ItemType& type) {
    if (!has_items(type)) {
        return false;
    }

    const auto it = std::find(equipped_items.begin(), equipped_items.end(), type);
    if (equipped_items.size() >= static_cast<size_t>(num_hotbar_slots)) {
        if (it != equipped_items.end()) {
            auto index = std::distance(equipped_items.begin(), it);
            std::swap(equipped_items[index], equipped_items[active_hotbar_slot]);
        } else {
            equipped_items[active_hotbar_slot] = type;
        }
    } else if (it == equipped_items.end()) {
        equipped_items.push_back(type);
    }

    return true;
}

bool GlobalPlayer::add_note(const std::string& note_name) {
    if (has_note(note_name)) {
        logger.info("Player already has note: %s", note_name.c_str());
        return false;
    }
    collected_notes.push_back(note_name);
    logger.info("Added note to player: %s", note_name.c_str());
    return true;
}

bool GlobalPlayer::has_note(const std::string& note_name) const {
    return std::find(collected_notes.begin(), collected_notes.end(), note_name) != collected_notes.end();
}

const ItemType* GlobalPlayer::active_hotbar_item() const {
    if (active_hotbar_slot < 0 || active_hotbar_slot >= static_cast<int>(equipped_items.size())) {
        return nullptr;
    }
    return &equipped_items[active_hotbar_slot];
}

bool GlobalPlayer::is_holding_item(const ItemType& type) const {
    const int active_slot = PlayerControlSystem::get_instance()->get_active_slot();
    return active_slot >= 0 && active_slot < static_cast<int>(equipped_items.size()) &&
           equipped_items[active_slot] == type;
}

void GlobalPlayer::age_up() {
    idle_path = "character/character_old_man";
    walk_path = "character/character_old_man_walking";

    if (registry.sprites.has(_entity)) {
        auto& sprite = registry.sprites.get(_entity);
        SpriteHandler::set_texture_of_sprite(sprite, idle_path);
        registry.animates.remove(g_player.entity());
        auto& player_animate = registry.animates.emplace(g_player.entity());
        AnimationStateHandler::add_animate_item(player_animate, sprite, true, 100.f);
    }
}

vec2 GlobalPlayer::get_world_spawn() {
    return world_spawn;
}

vec2 GlobalPlayer::get_respawn_loc() {
    return respawn_loc;
}

void GlobalPlayer::reset() {
    registry.remove_all_components_of(_entity);
    registry.remove_all_components_of(coordinates_text_entity);
    has_seen.clear();
    available_recipe.clear();
    equipable_slots.clear();
    equipped_items.clear();
    active_hotbar_slot = 0;
    last_direction = {0.f, 1.f};
    attack_cooldown_ms = 0.f;
    collected_notes.clear();
    idle_path = "character/character_orange";
    walk_path = "character/character_orange_walking";
    set_num_hotbar_slots(STARTING_HOTBAR_SLOTS);
    initialize();
}

std::string GlobalPlayer::get_idle_path() const {
    return idle_path;
}

std::string GlobalPlayer::get_walk_path() const {
    return walk_path;
}

std::string GlobalPlayer::get_death_path() const {
    return death_path;
}

GlobalPlayer g_player;
