#include "world_init.hpp"

#include "common.hpp"
#include "core/spawn_point_generator.hpp"
#include "ecs/item_definitions.hpp"
#include "ecs/registry.hpp"
#include "map.hpp"
#include "player.hpp"
#include "randomizer.hpp"
#include "render/animation_state_handler.hpp"
#include "render/sprite_handler.hpp"
#include "render/utilities.hpp"
#include "systems/physics/physics_system.hpp"
#include "tween/keyframes.hpp"

namespace {
constexpr Outline IMPORTANT_ITEM_OUTLINE = {2.f, vec4(0.56f, 0.35f, 0.83f, 1.f)};
}  // namespace

void create_tween_entity(const Entity& parent, bool delete_on_death, const std::vector<Keyframe>& frames, bool loop) {
    const auto tween_entity = Entity();
    const auto& parent_sprite = registry.sprites.get(parent);
    registry.sprites.insert(tween_entity, SpriteHandler::create_sprite(parent_sprite, parent_sprite.layer));
    const auto& nearest_item_transform = registry.transforms.get(parent);
    registry.transforms.emplace(tween_entity, nearest_item_transform.position, nearest_item_transform.rotation,
                                nearest_item_transform.scale);
    registry.tweens.emplace(tween_entity, delete_on_death, frames, loop);
}

void finish_hint(const Entity& hint, const std::vector<Keyframe>& frames, bool keep_parent) {
    if (!registry.transforms.has(hint) || !registry.sprites.has(hint)) {
        return;
    }

    const auto& hint_transform = registry.transforms.get(hint);
    const auto& hint_sprite = registry.sprites.get(hint);

    const auto tween_entity = Entity();
    registry.sprites.insert(tween_entity,
                            SpriteHandler::create_sprite(hint_sprite, hint_sprite.layer, hint_sprite.anchor));

    if (keep_parent && hint_transform.parent) {
        registry.transforms.emplace(tween_entity, tween_entity, hint_transform.parent, hint_transform.position,
                                    hint_transform.rotation, hint_transform.scale,
                                    registry.transforms.get(hint_transform.parent));
    } else {
        const auto world_transform = to_transform(to_model_matrix(hint_transform));
        registry.transforms.emplace(tween_entity, world_transform.position, world_transform.rotation,
                                    world_transform.scale);
    }

    registry.tweens.emplace(tween_entity, true, frames);
    registry.remove_all_components_of(hint);
}

void create_key_hint(const Entity& entity, const Entity& parent, const vec2& pos, int channel, int frame, float scale,
                     LayerType layer, bool extras) {
    if (registry.transforms.has(entity)) {
        return;
    }

    if (parent) {
        registry.transforms.emplace(entity, entity, parent, pos, 0.f, vec2(scale), registry.transforms.get(parent));
    } else {
        registry.transforms.emplace(entity, pos, 0.f, vec2(scale));
    }

    const char* texture_name = extras ? "keys_ui/keyboard_extra" : "keys_ui/keyboard_letters_symbols";
    Sprite sprite = SpriteHandler::create_sprite(texture_name, layer);
    SpriteHandler::set_channel_of_sprite(sprite, channel, frame);
    registry.sprites.insert(entity, sprite);
    registry.tweens.emplace(entity, false, TweenKeyframes::slow_pulse(900.f, 1.12f, 0.8f), true);
}

void create_mouse_hint(const Entity& entity, const Entity& parent, const vec2& pos, int channel, bool animate,
                       float scale, LayerType layer) {
    if (registry.transforms.has(entity)) {
        return;
    }

    if (parent) {
        registry.transforms.emplace(entity, entity, parent, pos, 0.f, vec2(scale), registry.transforms.get(parent));
    } else {
        registry.transforms.emplace(entity, pos, 0.f, vec2(scale));
    }

    auto& sprite = registry.sprites.emplace(entity, SpriteHandler::create_sprite("keys_ui/mouse_animated", layer));
    SpriteHandler::set_channel_of_sprite(sprite, channel);

    if (animate) {
        auto& animate = registry.animates.emplace(entity);
        AnimationStateHandler::add_animate_item(animate, sprite, true, 200.f);
    }
}

Entity create_ground_item(const ItemType& item, const vec2& pos, const std::string& texture_name, const int variants,
                          float scale, const std::vector<DropEntry>& drops) {
    const auto entity = Entity();
    registry.ground_nodes.insert(entity, {item});
    registry.interactables.emplace(entity);
    const bool has_drops = !drops.empty();
    if (!has_drops) {
        registry.items.insert(entity, {item});
    }

    const auto& t = registry.transforms.emplace(entity, pos, has_drops ? 0.f : Randomizer::get_random_float(0.f, 360.f),
                                                vec2(scale));
    registry.static_transforms.insert(entity, {to_optimized_model_matrix(t)});
    registry.proximities.insert(entity, {TILE_SIZE});
    std::string texture = texture_name;
    if (variants > 1) {
        const int rand = Randomizer::get_random_int(1, variants);
        texture = rand > 1 ? texture_name + "_" + std::to_string(rand) : texture;
    }
    registry.sprites.insert(entity, SpriteHandler::create_sprite("items/" + texture, LayerType::GROUND_OBJECTS));
    if (item_definitions[item].is_important) {
        registry.outlines.emplace(entity, IMPORTANT_ITEM_OUTLINE);
    }

    if (has_drops) {
        registry.loot_tables.insert(entity, {drops});
    }
    registry.saveables.emplace(entity);
    return entity;
}

Entity create_resource_node(const ItemType& type, const std::vector<DropEntry>& drops, const vec2& pos, float scale,
                            const int hp, const std::string& texture, const int variants, const std::string& mesh,
                            const std::vector<Keyframe>& death_frames, const ParticleType& particle_type,
                            const float probability, AABB aabb) {
    const auto entity = Entity();
    registry.resource_nodes.insert(entity, {type});
    registry.loot_tables.insert(entity, {drops});
    registry.healths.emplace(entity, hp);
    const auto& t = registry.transforms.emplace(entity, vec2(pos), 0.f, vec2(scale));
    registry.static_transforms.insert(entity, {to_optimized_model_matrix(t)});
    registry.proximities.insert(entity, {TILE_SIZE * 3.f});

    std::string selected_texture = texture;
    if (variants > 1) {
        const int rand = Randomizer::get_random_int(1, variants);
        selected_texture = rand > 1 ? texture + "_" + std::to_string(rand) : texture;
    }
    const Sprite& sp = registry.sprites.insert(
        entity, SpriteHandler::create_sprite("resources/" + selected_texture, LayerType::OBJECTS));
    std::unordered_map<CollisionType, TriangleMesh> mesh_bounds = {};
    if (mesh != "") {
        const TriangleMesh& entity_mesh = PhysicsSystem::get_instance()->get_new_coll_mesh(mesh, sp.texture);
        aabb = PhysicsSystem::generate_aabb_from_mesh(entity_mesh);

        // enable the line below to render mesh to screen
        registry.debug_meshes.emplace(entity);
        mesh_bounds[CollisionType::MOVEMENT] = entity_mesh;
    }
    const Collider col = {aabb, mesh_bounds};
    registry.colliders.insert(entity, col);

    if (death_frames.size() > 0) {
        registry.death_tweens.insert(entity, {death_frames});
    }

    if (particle_type != "" && Randomizer::get_random_float(0.f, 1.f) <= probability) {
        ParticleGeneratorGroup& group = registry.particle_generator_groups.get_or_emplace(entity);
        group.generators.emplace_back(particle_type);
    }

    const auto& item_def = item_definitions.at(type);
    if (item_def.contact_damage > 0) {
        Deadly d;
        d.damage = item_def.contact_damage;
        d.damage_player = true;
        d.contact_only = true;
        d.contact_cooldown_ms = 1000.f;  // deals damage per second (if the player keep on staying in contact)
        registry.deadlys.insert(entity, d);
    }

    registry.saveables.emplace(entity);

    return entity;
}

void create_decoration(const std::string& texture_name, const vec2& pos, const int variants, float scale) {
    const auto entity = Entity();
    std::string texture = texture_name;
    if (variants > 1) {
        const int rand = Randomizer::get_random_int(1, variants);
        texture += std::to_string(rand);
    }
    registry.transforms.emplace(entity, vec2(pos), 0.f, vec2(scale));
    registry.sprites.insert(entity, SpriteHandler::create_sprite(texture, LayerType::OBJECTS));
    registry.saveables.emplace(entity);
    registry.decorations.emplace(entity);
}

Entity create_chest(const vec2& pos, const std::vector<DropEntry>& drops) {
    const auto& def = creature_definitions["MIMIC"];
    const auto e = Entity();
    registry.interactables.emplace(e);
    registry.proximities.insert(e, {TILE_SIZE});
    const auto& t = registry.transforms.emplace(e, pos, 0.f, vec2(def.scale, std::abs(def.scale)));
    const auto& meshes = def.mesh_bounds;
    registry.colliders.insert(
        e, Collider{PhysicsSystem::generate_aabb_from_mesh(meshes.at(CollisionType::ATTACK)), meshes});
    registry.static_transforms.insert(e, {to_optimized_model_matrix(t)});
    registry.sprites.insert(e, SpriteHandler::create_sprite("creatures/hostile/mimic/idle", LayerType::OBJECTS));
    registry.loot_tables.insert(e, {drops});
    registry.saveables.emplace(e);
    registry.chests.emplace(e);
    return e;
}

void create_attack_trigger(const Entity& owner, int damage, float range, const std::vector<ItemType>& allowed_items,
                           const std::vector<CreatureType>& allowed_creatures, bool damage_player, const float angle) {
    const vec2 unit_direction = vec2(cos(radians(angle)), sin(radians(angle)));
    const float offset = TILE_SIZE * range / 2.f;
    // Place the deadly in the direction of player
    const Entity attack;

    assert(registry.transforms.has(owner));
    const auto& owner_transform = registry.transforms.get(owner);
    assert(owner_transform.parent.id() == 0);
    registry.transforms.emplace(attack, owner_transform.position + offset * unit_direction, angle, vec2(range, 1.f));

    registry.deadlys.insert(attack, {owner, damage, allowed_items, allowed_creatures, damage_player});

    // Only allow the projectile to live for one frame
    registry.lifespans.insert(attack, {0.f});

    auto trigger_sprite = SpriteHandler::create_sprite("effects/trigger", LayerType::EFFECTS);
    registry.sprites.insert(attack, trigger_sprite);

    auto mesh = PhysicsSystem::get_instance()->get_new_coll_mesh("attack/square", trigger_sprite.texture);
    PhysicsSystem::scale_local_points(mesh, vec2(range, 1.f));

    const auto aabb = PhysicsSystem::get_instance()->generate_aabb_from_mesh(mesh);
    auto& collider = registry.colliders.emplace(attack);
    collider.box = aabb;
    collider.mesh_bounds[CollisionType::MOVEMENT] = {};
    collider.mesh_bounds[CollisionType::ATTACK] = mesh;

    // Add a small velocity to the projectile so its physics simulated for collisions (hack)
    registry.motions.emplace(attack, vec2(1e-2f, 0.f));

    ParticleSpawnParams params;
    params.direction = unit_direction;
    params.offset_forward_range = 12.f;

    ParticleGeneratorGroup& group = registry.particle_generator_groups.get_or_emplace(attack);
    group.generators.emplace_back("SLASH", params, false);

    // Add a debug mesh
    registry.debug_meshes.emplace(attack);
}

void create_old_man() {
    // old man spawns at house
    const auto old_man = Entity();
    registry.transforms.emplace(old_man, Map::get_instance()->get_object_location("old_man"), 0.f, vec2(1.f));

    auto& sprite = registry.sprites.emplace(
        old_man, SpriteHandler::create_sprite("old_man", LayerType::OBJECTS, Anchors::CENTER, 0, 0));
    auto& animate = registry.animates.emplace(old_man);
    AnimationStateHandler::add_animate_item(animate, sprite, true, 150.0f);

    registry.interactables.emplace(old_man);
    registry.npcs.insert(old_man, {"Old Man"});
    Proximity prox;
    prox.threshold_distance = 20.f;
    registry.proximities.insert(old_man, prox);
    registry.colliders.emplace(old_man, AABB(0.f, 8.f, 8.f, 8.f));
    registry.outlines.emplace(old_man, IMPORTANT_ITEM_OUTLINE);
    registry.saveables.emplace(old_man);
}

void spawn_bucket_near_well() {
    const auto entity = Entity();
    vec2 bucket_map_position = Map::get_instance()->get_object_location("water_bucket");
    bucket_map_position.x -= 10.f;
    registry.transforms.emplace(entity, bucket_map_position, 0.f, vec2(1.f));
    registry.static_transforms.insert(entity, {to_optimized_model_matrix(registry.transforms.get(entity))});
    registry.sprites.insert(entity, SpriteHandler::create_sprite("items/water_bucket", LayerType::OBJECTS));
    registry.interactables.emplace(entity);
    registry.proximities.insert(entity, {TILE_SIZE});
    registry.reusables.emplace(entity);
    registry.water_sources.emplace(entity);
    registry.colliders.emplace(entity, AABB(vec2(16.f, 20.f)));
    registry.outlines.emplace(entity, IMPORTANT_ITEM_OUTLINE);
    registry.saveables.emplace(entity);
}

void create_final_chest() {
    auto entity = Entity();
    registry.transforms.emplace(entity, Map::get_instance()->get_object_location("final_chest"), 0.f, vec2(1.f));
    registry.sprites.emplace(
        entity, SpriteHandler::create_sprite("structures/final_chest", LayerType::OBJECTS, Anchors::CENTER));
    registry.proximities.emplace(entity, Proximity{20.f});
    auto& collider = registry.colliders.emplace(entity);
    collider.box = AABB(0.f, 8.f, 8.f, 8.f);
    registry.npcs.insert(entity, {"Final Chest"});
    registry.saveables.emplace(entity);
}

void spawn_fixed_position_objects() {
    auto test = Map::get_instance()->get_fixed_spawn_locations();
    for (const auto& [object_type, locs] : Map::get_instance()->get_fixed_spawn_locations()) {
        for (const vec2& loc : locs) {
            bool spawned = false;
            Entity spawned_entity = Entity();
            if (object_type == "obstacle_tree") {
                spawned = true;
                spawned_entity = create_resource_node(
                    "TREE", {{"LOG", 2, 4, 1.f}, {"APPLE", 0, 2, 0.4f}}, loc, TREE_SCALE, 5,
                    "pixel_16_woods/round_tree", 1, "arch_round_tree",
                    TweenKeyframes::tree_fall_and_fade(vec2(-3.f, -TILE_SIZE * 0.5f * 36.f / 28.f)), "LEAF", 0.3f);
            } else if (object_type == "obstacle_roots") {
                spawned = true;
                spawned_entity = create_resource_node("ROOTS", {{"LOG", 1, 2, 1.f}}, loc,
                                                      1.f + Randomizer::get_random_float(0.f, 0.5f), 3, "roots/roots",
                                                      4, "", TweenKeyframes::fade_out(1.f), "", 0.f);
            }

            if (spawned) {
                const Collider& col = registry.colliders.get(spawned_entity);
                const Transform& t = registry.transforms.get(spawned_entity);
                SpawnPointGenerator::get_instance()->get_spatial_hash().insert_aabb(loc, col.box, t.scale, 16.f,
                                                                                    spawned_entity);
            }
        }
    }
}

vec2 find_scatter_position(vec2 origin, float min_dist, float max_dist, int max_attempts) {
    for (int attempt = 0; attempt < max_attempts; ++attempt) {
        const float angle = Randomizer::get_random_float(0.f, 2.f * static_cast<float>(M_PI));
        const float distance = Randomizer::get_random_float(min_dist, max_dist);
        const vec2 candidate = origin + vec2(cos(angle) * distance, sin(angle) * distance);
        const float half_size = 0.1f / 2.f;
        if (!Map::get_instance()->is_collidable(AABB(half_size, half_size), Transform(candidate))) {
            return candidate;
        }
    }
    return origin;
}

void create_note(const vec2& position, const std::string& note_name) {
    auto note_entity = create_ground_item("NOTE", position, "note", 1, NOTE_SCALE);
    registry.note_items.insert(note_entity, {note_name});
}

void create_puzzle_note_in_sequence(const vec2& position) {
    const int moon_puzzle_complete = registry.finished_puzzles.has(registry.moon_puzzle_controllers.entities[0]);
    const int music_puzzle_complete = registry.finished_puzzles.has(registry.music_memory_controllers.entities[0]);
    const int maze_puzzle_complete = registry.finished_puzzles.has(registry.maze_controllers.entities[0]);

    const auto num_complete = moon_puzzle_complete + music_puzzle_complete + maze_puzzle_complete;
    assert(num_complete > 0);

    const std::string note_name = "PUZZLE_" + std::to_string(num_complete);
    create_note(position, note_name);

    // Increase the item slot to the max after 2 puzzles
    if (num_complete == 2) {
        g_player.set_num_hotbar_slots(GlobalPlayer::MAX_HOTBAR_SLOTS);
    }
}
