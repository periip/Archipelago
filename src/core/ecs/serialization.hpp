#pragma once

#include "../../json/glm.hpp"
#include "../logger.hpp"
#include "components.hpp"
#include "creature_definitions.hpp"
#include "item_definitions.hpp"
#include "nlohmann/detail/macro_scope.hpp"
#include "particle_definitions.hpp"
#include "systems/physics/physics_system.hpp"
#include "tween/easing_functions.hpp"

inline Logger& get_serial_logger() {
    static auto logger = Logger("Serialization", LoggerCategory::Core);
    return logger;
}

// clang-format off
NLOHMANN_JSON_SERIALIZE_ENUM(Game::State, {
    {Game::State::PLAYING, "PLAYING"},
    {Game::State::PAUSED, "PAUSED"},
    {Game::State::CUTSCENE, "CUTSCENE"}
});

NLOHMANN_JSON_SERIALIZE_ENUM(WeatherType, {
     {WeatherType::CLEAR, "CLEAR"}, 
     {WeatherType::CLOUDY, "CLOUDY"}, 
     {WeatherType::RAIN, "RAIN"}
});

NLOHMANN_JSON_SERIALIZE_ENUM(TideState, {
    {TideState::LOW, "LOW"},
    {TideState::INCREASING, "INCREASING"},
    {TideState::HIGH, "HIGH"},
    {TideState::DECREASING, "DECREASING"}
});

NLOHMANN_JSON_SERIALIZE_ENUM(TutorialGoalId, {
    {TutorialGoalId::MOVE_W, "MOVE_W"},
    {TutorialGoalId::MOVE_A, "MOVE_A"},
    {TutorialGoalId::MOVE_S, "MOVE_S"},
    {TutorialGoalId::MOVE_D, "MOVE_D"},
    {TutorialGoalId::SPRINT, "SPRINT"},
    {TutorialGoalId::OPEN_INVENTORY, "OPEN_INVENTORY"},
    {TutorialGoalId::OPEN_CRAFTING, "OPEN_CRAFTING"},
    {TutorialGoalId::OPEN_MAP, "OPEN_MAP"},
    {TutorialGoalId::OPEN_NOTE, "OPEN_NOTE"},
    {TutorialGoalId::ATTACK, "ATTACK"},
    {TutorialGoalId::SCROLL_HOTBAR, "SCROLL_HOTBAR"},
    {TutorialGoalId::HOTBAR_1, "HOTBAR_1"},
    {TutorialGoalId::HOTBAR_2, "HOTBAR_2"},
    {TutorialGoalId::HOTBAR_3, "HOTBAR_3"},
    {TutorialGoalId::HOTBAR_4, "HOTBAR_4"},
    {TutorialGoalId::HOTBAR_5, "HOTBAR_5"},
    {TutorialGoalId::HOTBAR_6, "HOTBAR_6"}
});

NLOHMANN_JSON_SERIALIZE_ENUM(CreatureState, {
    {CreatureState::IDLE, "IDLE"},
    {CreatureState::WALK, "WALK"},
    {CreatureState::ATTACK, "ATTACK"},
    {CreatureState::DEAD, "DEAD"}
});


NLOHMANN_JSON_SERIALIZE_ENUM(CreatureBehavior, {
    {CreatureBehavior::PASSIVE, "PASSIVE"},
    {CreatureBehavior::NEUTRAL, "NEUTRAL"},
    {CreatureBehavior::HOSTILE, "HOSTILE"}
});

NLOHMANN_JSON_SERIALIZE_ENUM(CollisionType, {
    {CollisionType::MOVEMENT, "MOVEMENT"}, 
    {CollisionType::ATTACK, "ATTACK"}
});

NLOHMANN_JSON_SERIALIZE_ENUM(LayerType, {
    {LayerType::BACKGROUND, "BACKGROUND"},
    {LayerType::GROUND_OBJECTS, "GROUND_OBJECTS"},
    {LayerType::OBJECTS, "OBJECTS"},
    {LayerType::EFFECTS, "EFFECTS"},
    {LayerType::OBJECTS_HUD, "OBJECTS_HUD"},
    {LayerType::UI, "UI"}
});

NLOHMANN_JSON_SERIALIZE_ENUM(TimeOfDay, {
    {TimeOfDay::DAWN, "DAWN"},
    {TimeOfDay::DAY, "DAY"},
    {TimeOfDay::DUSK, "DUSK"},
    {TimeOfDay::NIGHT, "NIGHT"},
});

NLOHMANN_JSON_SERIALIZE_ENUM(EasingType, {
    {EasingType::LINEAR, "LINEAR"},
    {EasingType::EASE_IN_QUAD, "EASE_IN_QUAD"},
    {EasingType::EASE_OUT_QUAD, "EASE_OUT_QUAD"}
});
// clang-format off

// Struct serialization definitions

// Tutorial Goal
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(TutorialGoal, completed);

// World State
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(WorldTime, day_duration_ms, time_ms, day, day_progress_ms, todays_weather, tide, current_tide);

// Components
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(CreatureTimer, wander_cooldown, attack_cooldown, hit_timer, attack_timer, stuck_timer);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(Creature, type, target_position, speed, detection_radius, attack_range, attack_damage, state, is_aggro, is_triggered, last_position, timers);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(Deadly, damage, allowed_items, allowed_creatures, damage_player);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(Lifespan, ms);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(Health, hp, max_hp);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(Vitals, hunger, hunger_timer_ms, hunger_decay_time_ms, thirst, thirst_timer_ms, thirst_decay_time_ms, health_regen_timer_ms);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(Interactable, a_requisites);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(Proximity, threshold_distance);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(Collision, other);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(Inventory, max_stacks, used_stacks, items);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(Item, type, count);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(ResourceNode, type);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(NoteItem, note_name);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(Transform, position, rotation, scale, parent, children);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(Motion, velocity);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(AABB, top_left, top_right, bottom_left, bottom_right, block_movement, offset);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(Triangle, points);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(NPC, name);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(StaticTransform, model_matrix);

inline void to_json(nlohmann::json& j, const TriangleMesh& tm) {
    j = {{"mesh_name", tm.mesh_name},
         {"texture_path", tm.texture_path},
         {"offset_x", tm.offset.x},
         {"offset_y", tm.offset.y}};
}

inline void from_json(const nlohmann::json& j, TriangleMesh& tm) {
    std::string mesh_name = j.value("mesh_name", "");
    std::string texture_path = j.value("texture_path", "");
    vec2 offset = vec2(j.value("offset_x", 0.f), j.value("offset_y", 0.f));

    if (!mesh_name.empty() && !texture_path.empty()) {
        Texture t = RenderSystem::get_instance()->query_texture(texture_path);
        tm = PhysicsSystem::get_instance()->get_new_coll_mesh(mesh_name, t, offset);
    } else {
        tm = TriangleMesh();
    }
}

inline void to_json(nlohmann::json& j, const ParticleSpawnParams& p) {
    j = nlohmann::json::object();
    if (p.direction) j["direction"] = *p.direction;
    if (p.offset_forward) j["offset_forward"] = *p.offset_forward;
    if (p.offset_forward_range) j["offset_forward_range"] = *p.offset_forward_range;
    if (p.offset_lateral) j["offset_lateral"] = *p.offset_lateral;
    if (p.offset_lateral_range) j["offset_lateral_range"] = *p.offset_lateral_range;
    if (p.particles_per_second) j["particles_per_second"] = *p.particles_per_second;
    if (p.spawn_offset) j["spawn_offset"] = *p.spawn_offset;
}

inline void from_json(const nlohmann::json& j, ParticleSpawnParams& p) {
    if (j.contains("direction")) p.direction = j["direction"].get<vec2>();
    if (j.contains("offset_forward")) p.offset_forward = j["offset_forward"].get<float>();
    if (j.contains("offset_forward_range")) p.offset_forward_range = j["offset_forward_range"].get<float>();
    if (j.contains("offset_lateral")) p.offset_lateral = j["offset_lateral"].get<float>();
    if (j.contains("offset_lateral_range")) p.offset_lateral_range = j["offset_lateral_range"].get<float>();
    if (j.contains("particles_per_second")) p.particles_per_second = j["particles_per_second"].get<int>();
    if (j.contains("spawn_offset")) p.spawn_offset = j["spawn_offset"].get<vec2>();
}

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(ParticleGenerator, type, spawn_rate, timer, lifetime, spawn_params, is_active);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(ParticleGeneratorGroup, generators);

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(Collider, box, mesh_bounds);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(AnimateItem, loop, pop_when_complete, propagate_frame, interval, texture, channel, frame);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(Animate, timer, item_stack);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(Footstep, sound_group_id, frequency_ms, timer_ms, volume);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(MusicMemoryController, is_activated, solve_state,
                                                solve_stage, play_sound_timer, play_sound_idx, correct_sequence,
                                                children);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(MusicMemoryBlock, id);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(MoonPuzzleController, is_activated, alt_state, stage,
                                                 final_stage, controller_id, max_spawn, spawned_amount,
                                                 spawn_interval, spawn_timer, children, indicators);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(MoonPuzzleBlock, stage);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(Text, layer, color, font_name, data);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(Sprite, layer, channel, frame, anchor, texture);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(Tween, destroy_on_complete, loop, timer, index, curr_state, keyframes);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(DeathTween, frames);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(DropEntry, item, min, max, chance);
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(LootTable, drops);

inline void to_json(nlohmann::json& j, const Texture& t) {
    j = {{"path", t.get_path()}};
}

inline void from_json(const nlohmann::json& j, Texture& t) {
    std::string path = j.value("path", "error");
    t = RenderSystem::get_instance()->query_texture(path);
}

// TODO(Leave)(peyton): How to save tweens w/ function pointers?

// Global pointer to a map used during loading to translate old IDs to new ones
inline std::unordered_map<unsigned int, Entity>* g_load_id_map = nullptr;

void to_json(nlohmann::json& j, const Entity& e);
void to_json(nlohmann::json& j, const std::vector<Entity>& ev);
void from_json(const nlohmann::json& j, Entity& e);

void from_json(const nlohmann::json& j, ItemDefinition& def);
void from_json(const nlohmann::json& j, CreatureDefinition& def);
void from_json(const nlohmann::json& j, ParticleDefinition& def);

void to_json(nlohmann::json& j, const std::vector<Keyframe>& kv);
void from_json(const nlohmann::json& j, std::vector<Keyframe>& kv);
void to_json(nlohmann::json& j, const Keyframe& kf);
void from_json(const nlohmann::json& j, Keyframe& kf);

void to_json(nlohmann::json&, const StaticTransform& st);
