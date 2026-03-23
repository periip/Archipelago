#include "player.hpp"

#include "../core/sound_engine.hpp"
#include "core/player.hpp"
#include "ecs/item_definitions.hpp"
#include "ecs/registry.hpp"
#include "logger.hpp"
#include "render/animation_state_handler.hpp"
#include "render/layers.hpp"
#include "render/sprite_handler.hpp"
#include "systems/notification_system.hpp"
#include "systems/physics/physics_system.hpp"
#include "systems/player_control_system.hpp"
#include "tween/keyframes.hpp"
#include "utilities.hpp"
using glm::mat4;
using glm::ortho;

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
    registry.healths.emplace(_entity, STARTING_HP);
    registry.vitals.emplace(_entity, MAX_HUNGER, 30.f * 1000.f, MAX_THIRST, 45.f * 1000.f);

    registry.footsteps.emplace(_entity, "player/grass", 333.f, 0.3f);
    registry.saveables.emplace(_entity);
    reinitialize_particle_generators();
    logger = Logger("GlobalPlayer", LoggerCategory::Core);
    logger.info("Player initialized");
}

void GlobalPlayer::reinitialize_particle_generators() {
    // Clear existing particle generators
    if (registry.particle_generator_groups.has(_entity)) {
        registry.particle_generator_groups.remove(_entity);
    }

    ParticleGeneratorGroup& group = registry.particle_generator_groups.get_or_emplace(_entity);
    ParticleSpawnParams params;
    params.offset_forward = 5.f;
    params.offset_lateral_range = 5.f;

    // Offset particle spawn to bottom of player AABB
    const float min_y = std::min(
        {registry.colliders.get(_entity).box.top_left.y, registry.colliders.get(_entity).box.top_right.y,
         registry.colliders.get(_entity).box.bottom_left.y, registry.colliders.get(_entity).box.bottom_right.y});
    params.spawn_offset = vec2(0.f, min_y * registry.transforms.get(_entity).scale.y);
    group.generators.emplace_back("FOOTSTEP_DUST", params, false);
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

    // if there exists any prev death visual, remove it
    if (has_death_visual) {
        if (registry.transforms.has(death_visual_entity)) {
            registry.remove_all_components_of(death_visual_entity);
        }
        has_death_visual = false;
        death_visual_entity = Entity();
    }

    // snapshot player data
    const bool had_sprite = registry.sprites.has(_entity);
    const bool had_animate = registry.animates.has(_entity);

    // tween if the sprite still exists
    if (had_sprite) {
        // snapshots before any removal
        const Transform captured_transform = registry.transforms.get(_entity);
        const Sprite captured_sprite = registry.sprites.get(_entity);

        // Remove from player entity
        if (had_animate) {
            registry.animates.remove(_entity);
        }
        registry.sprites.remove(_entity);

        // create the visual entity
        Entity visual = Entity();
        registry.transforms.insert(visual, captured_transform);
        registry.sprites.insert(visual, captured_sprite);
        registry.tweens.emplace(visual, true, TweenKeyframes::death_fade(1000.f));

        death_visual_entity = visual;
        has_death_visual = true;
    } else {
        if (had_animate) {
            registry.animates.remove(_entity);
        }
    }

    // TODO(peyton): Make it so these create interactable ground loots
    // Copy so we can safely delete items while iterating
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

        for (int i = 0; i < item.second; i++) {
            const float rand = Randomizer::get_random_float(0.f, 1.f);
            // 30% chance to drop the item
            if (rand <= 0.3f) {
                remove_items(item.first, 1);
            }
        }
    }

    NotificationSystem::get_instance()->create_notification("You have died");
}

void GlobalPlayer::respawn() {

    // reset death_visual_entity
    if (has_death_visual) {
        if (registry.transforms.has(death_visual_entity)) {
            registry.remove_all_components_of(death_visual_entity);
        }
        death_visual_entity = Entity();
        has_death_visual = false;
    }
    transform().position = world_spawn;
    health().hp = MAX_HP;
    vitals() = {MAX_HUNGER, MAX_THIRST};
    motion().velocity = vec2(0.f);
    attack_cooldown_ms = 0.f;

    is_dead = false;
    death_elapsed_ms = 0.f;

    // add back player
    if (registry.animates.has(_entity)) {
        registry.animates.remove(_entity);
    }
    if (registry.sprites.has(_entity)) {
        registry.sprites.remove(_entity);
    }

    auto& sprite = registry.sprites.insert(_entity, SpriteHandler::create_sprite(idle_path, LayerType::OBJECTS));
    auto& animate = registry.animates.emplace(_entity);
    AnimationStateHandler::add_animate_item(animate, sprite, idle_path, true, 100.f, 0, -1);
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
        if (inventory_items[type] + amount < item.max_stack) {
            inventory_items[type] += amount;
            return true;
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

bool GlobalPlayer::is_holding_item(const ItemType& type) const {
    const int active_slot = PlayerControlSystem::get_instance()->get_active_slot();
    return active_slot >= 0 && active_slot < static_cast<int>(equipable_slots.size()) &&
           equipable_slots[active_slot] == type;
}

void GlobalPlayer::set_world_spawn(float x, float y) {
    world_spawn = {x, y};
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
