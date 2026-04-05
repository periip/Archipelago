#pragma once
#include "ecs/components.hpp"
#include "ecs/entity.hpp"

void create_tween_entity(const Entity& parent, bool delete_on_death, const std::vector<Keyframe>& frames,
                         bool loop = false);
void finish_hint(const Entity& hint, const std::vector<Keyframe>& frames, bool keep_parent = false);
Entity create_chest(const vec2& pos, const std::vector<DropEntry>& drops);

/**
 * Precondition: The texture variants must be named as follows
 * texture_name
 * texture_name_2
 * texture_name_3
 * ...
 */
Entity create_ground_item(const ItemType& item, const vec2& pos, const std::string& texture_name, int variants = 1,
                          float scale = 1, const std::vector<DropEntry>& drops = {});
Entity create_resource_node(const ItemType& type, const std::vector<DropEntry>& drops, const vec2& pos, float scale,
                            const int hp, const std::string& texture, int variants, const std::string& mesh,
                            const std::vector<Keyframe>& death_frames, const ParticleType& particle_type = "",
                            const float probability = 1.f, AABB aabb = {});

void create_attack_trigger(const Entity& owner, int damage, float range, const std::vector<ItemType>& allowed_items,
                           const std::vector<CreatureType>& allowed_creatures, bool damage_player, float angle);

void create_key_hint(const Entity& entity, const Entity& parent, const vec2& pos, int channel, int frame,
                     float scale = 0.8f, LayerType layer = LayerType::OBJECTS_HUD, bool extras = false);
void create_mouse_hint(const Entity& entity, const Entity& parent, const vec2& pos, int channel, bool animate = true,
                       float scale = 0.35f, LayerType layer = LayerType::OBJECTS_HUD);
void create_decoration(const std::string& texture_name, const vec2& pos, const int variants, float scale);
void create_old_man();
void spawn_bucket_near_well();
void create_final_chest();

void spawn_fixed_position_objects();

vec2 find_scatter_position(vec2 origin, float min_dist, float max_dist, int max_attempts = 20);

void create_note(const vec2& position, const std::string& note_type);

// Creates a note in the sequence of puzzle completion
void create_puzzle_note_in_sequence(const vec2& position);

// TODO(Leave)(Perry): This is not a sustainable system
constexpr float SMALL_ITEM_SCALE = 0.75f;
constexpr float TWIG_SCALE = SMALL_ITEM_SCALE;
constexpr float SEASHELL_SCALE = SMALL_ITEM_SCALE;
constexpr float MAP_SCALE = 1.0f;
constexpr float NOTE_SCALE = 0.5f;
constexpr float TREE_SCALE = 4.f;
constexpr float BUSH_SCALE = SMALL_ITEM_SCALE;
constexpr float PEBBLE_SCALE = SMALL_ITEM_SCALE * 2;
