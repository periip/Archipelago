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
#include "tween/keyframes.hpp"
#include "utilities.hpp"
#include "world_init.hpp"

using glm::mat4;
using glm::ortho;

namespace {
// Tracks item types for which a "max stack" notification has already been shown.
// Cleared when the item is successfully added, so the notification re-triggers
// only after the player picks up more of that item successfully first.
std::set<ItemType> notified_max_stack;
}  // namespace

void GlobalPlayer::initialize() {
    _entity = Entity();

    // this maintains +/-128 pixel wide and +/-90
    const float ASPECT_RATIO = 1024.f / 720.f;
    _vfov = _FOV / ASPECT_RATIO;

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
    registry.vitals.emplace(_entity, 2, 30.f * 1000.f, 2, 45.f * 1000.f);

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
    is_dead = true;
    logger.info("Player has died.");
    death_elapsed_ms = 0.f;
    attack_cooldown_ms = 0.f;

    health() = 0.f;
    motion().velocity = vec2(0.f);

    if (registry.animates.has(_entity)) {
        registry.animates.remove(_entity);
    }

    const vec2 death_pos = transform().position;
    auto items = inventory().items;
    for (auto& item : items) {
        const ItemType& type = item.first;
        if (item_definitions[type].is_equipable) {
            continue;
        }

        // Cannot drop the map
        if (type == "MAP") {
            continue;
        }

        // for (int i = 0; i < item.second; i++) {
        //     const float rand = Randomizer::get_random_float(0.f, 1.f);
        //     // 30% chance to drop the item
        //     if (rand <= 0.3f) {
        //         remove_items(item.first, 1);
        //     }
        // }
        const std::string texture_id = to_snake_case(std::string(item_definitions[type].clean_name));
        for (int i = 0; i < item.second; i++) {
            const float rand = Randomizer::get_random_float(0.f, 1.f);
            // 30% chance to drop the item
            if (rand <= 0.3f) {
                // Scatter with collision check (same pattern as LootSystem)
                vec2 scatter_pos = death_pos;
                for (int attempt = 0; attempt < 20; ++attempt) {
                    const float angle = Randomizer::get_random_float(0.f, 2.f * static_cast<float>(M_PI));
                    const float distance = Randomizer::get_random_float(TILE_SIZE * 0.5f, TILE_SIZE * 0.5f);
                    const vec2 candidate = death_pos + vec2(cos(angle) * distance, sin(angle) * distance);
                    const float half_size = 0.1f / 2.f;
                    if (!Map::get_instance()->is_collidable(AABB(half_size, half_size), candidate)) {
                        scatter_pos = candidate;
                        break;
                    }
                }
                // make the dropped on ground item texture smaller: 0.7
                create_ground_item(type, scatter_pos, texture_id, 1.0, 0.7f);
                remove_items(item.first, 1);
            }
        }
    }

    NotificationSystem::get_instance()->create_notification("You have died");
}

void GlobalPlayer::respawn() {
    // if the player died on the desert island, spawn them near the after fixed bridge
    if (g_player.transform().position.x > 2960.f) {
        transform().position = {2965.f, 3637.f};
    } else {
        // put them back to the main island shore
        transform().position = world_spawn;
    }
    // transform().position = {373.f, 3710.f};
    // transform().position = respawn_loc;
    health().hp = MAX_HP;
    vitals() = {MAX_HUNGER, MAX_THIRST};
    motion().velocity = vec2(0.f);
    attack_cooldown_ms = 0.f;

    is_dead = false;
    death_elapsed_ms = 0.f;

    if (registry.sprites.has(_entity)) {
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

            bool visited = true;
            for (const auto& entry : definition.recipe) {
                // check if the all the item in that recipe has seen by the player
                if (!has_seen.count(entry.first)) {
                    visited = false;
                    break;
                }
            }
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
            notified_max_stack.erase(type);  // reset so it can fire again if stack fills later
            return true;
        }
        if (!notified_max_stack.count(type)) {
            notified_max_stack.insert(type);
            NotificationSystem::create_notification(std::string(item.clean_name) + " is at max stack!",
                                                    to_snake_case(std::string(item.clean_name)));
        }
    } else {
        if (inventory.used_stacks < inventory.max_stacks) {
            if (amount <= item.max_stack) {
                // Add this item to the players inventory
                inventory_items[type] = amount;
                inventory.used_stacks += 1;
            }
            // TODO(Leave)(Peyton): Eventually we will have more equipables than slots so the system will need to
            // support that
            if (item.is_equipable) {
                // add this item to the player's hotbar
                const bool already_in_slots =
                    std::find(equipable_slots.begin(), equipable_slots.end(), type) != equipable_slots.end();
                if (!already_in_slots && static_cast<int>(equipable_slots.size()) < MAX_HOTBAR_SLOTS) {
                    equipable_slots.push_back(type);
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
    return remove_items(type, 1);
}

bool GlobalPlayer::equip_item(const ItemType& /*type*/) {
    // TODO(Leave)(Peyton): handle equipping items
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
    if (active_hotbar_slot < 0 || active_hotbar_slot >= static_cast<int>(equipable_slots.size())) {
        return nullptr;
    }
    return &equipable_slots[active_hotbar_slot];
}

bool GlobalPlayer::is_holding_item(const ItemType& type) const {
    const int active_slot = PlayerControlSystem::get_instance()->get_active_slot();
    return active_slot >= 0 && active_slot < static_cast<int>(equipable_slots.size()) &&
           equipable_slots[active_slot] == type;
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

GlobalPlayer g_player;
