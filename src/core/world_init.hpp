#pragma once
#include "ecs/components.hpp"
#include "ecs/entity.hpp"

void create_tween_entity(const Entity& parent, bool delete_on_death, const std::vector<Keyframe>& frames,
                         bool loop = false);
void create_ground_item(const ItemType& item, const vec2& pos, const std::string& texture_name, int variants = 1,
                        float scale = 1);
void create_resource_node(const ItemType& item, const vec2& pos, float scale, int min_drops, int max_drops, int hp,
                          const std::string& texture, const std::string& mesh = "",
                          const std::vector<Keyframe>& death_frames = {});
void create_attack_trigger(int damage, float range, const std::vector<ItemType>& allowed_items,
                           const std::vector<CreatureType>& allowed_creatures, bool damage_player, const vec2& origin,
                           const float angle);

// TODO(Perry): This is not a sustainable system
constexpr float SMALL_ITEM_SCALE = 0.75f;
constexpr float TWIG_SCALE = SMALL_ITEM_SCALE;
constexpr float SEASHELL_SCALE = SMALL_ITEM_SCALE;
constexpr float MAP_SCALE = 1.0f;
constexpr float TREE_SCALE = 4.f;
constexpr float BUSH_SCALE = SMALL_ITEM_SCALE;
constexpr float PEBBLE_SCALE = SMALL_ITEM_SCALE * 2;
