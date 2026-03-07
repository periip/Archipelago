#pragma once
#include <functional>
#include <vector>

#include "core/common.hpp"
#include "core/format.hpp"
#include "entity.hpp"
#include "json/glm.hpp"
#include "render/layers.hpp"
#include "render/texture.hpp"
#include "systems/creatures/creature_constants.hpp"
#include "tween/easing_functions.hpp"

using glm::vec2;
using glm::vec3;
using glm::vec4;

inline void to_json(nlohmann::json& j, const Entity& e) {
    j = (unsigned int)e;
}

inline void from_json(const nlohmann::json& j, Entity& e) {
    e = Entity(j.get<unsigned int>());
}

enum class CreatureState { IDLE, WANDERING, FLEEING, ATTACKING, CHASING };
enum class AnimationState { IDLE, WALK, TURN, EAT, ATTACK, HURT };

enum CreatureType { BUNNY, COW, CHICKEN, GOOSE, WOLF, SLIME, SKELETON, MIMIC, MAX_CREATURES };
enum class CreatureBehavior { PASSIVE, NEUTRAL, HOSTILE };

enum ItemType {
    TWIG,
    PEBBLE,
    LOG,
    APPLE,
    SEASHELL,
    WOODEN_AXE,
    SHELL_SWORD,
    BONE_SWORD,
    SLEEPING_BAG,
    RABBIT_FOOT,
    RABBIT_MEAT,
    WINGS,
    BEEF,
    LEATHER,
    FEATHERS,
    POULTRY,
    BOSTON_CREAM_DOUGHNUT,
    PELT,
    SLIME_BALL,
    BONES,
    BLUE_MOON_WEED_FLOWER,
    MAP,
    MAX_ITEMS
};

// NPCs like bunnies, Yeti, wolves
struct Creature {
    CreatureType type;
    vec2 target_position = {0, 0};

    float speed;
    float detection_radius;
    float attack_range = 1.f;
    int attack_damage = 1;
    float wander_cooldown = 0.f;

    CreatureState state = CreatureState::IDLE;
    AnimationState ani_state = AnimationState::IDLE;
    AnimationState last_ani_state = AnimationState::IDLE;
    bool is_aggro = false;
    bool is_triggered = false;

    vec2 last_position = {0, 0};
    // Timer to track how long the creature has been stuck
    float stuck_timer = STUCK_TIME_LIMIT;

    float attack_cooldown = 0.f;
    NLOHMANN_DEFINE_TYPE_INTRUSIVE(Creature, type, target_position, speed, detection_radius, attack_range,
                                   attack_damage, wander_cooldown, state, ani_state, last_ani_state, is_aggro,
                                   is_triggered, last_position, stuck_timer, attack_cooldown);
};

// used for Entities that cause damage
struct Deadly {
    int damage;
    std::vector<ItemType> allowed_items;
    std::vector<CreatureType> allowed_creatures;
    bool damage_player;
    NLOHMANN_DEFINE_TYPE_INTRUSIVE(Deadly, damage, allowed_items, allowed_creatures, damage_player);
};

struct Lifespan {
    float ms;
    NLOHMANN_DEFINE_TYPE_INTRUSIVE(Lifespan, ms);
};

// used for Entities that can die
struct Health {
    int hp;
    int max_hp;

    Health() : hp(0), max_hp(0) {}

    Health(int a_hp) : hp(a_hp), max_hp(a_hp) {}

    NLOHMANN_DEFINE_TYPE_INTRUSIVE(Health, hp, max_hp);
};

// Entities that can be interacted with by the player
struct Interactable {
    std::vector<ItemType> a_requisites;

    Interactable(const std::vector<ItemType>& requisites = {}) : a_requisites(requisites) {}

    NLOHMANN_DEFINE_TYPE_INTRUSIVE(Interactable, a_requisites);
};

struct Interacted {};

struct Hint {};

// Entities with this component will be tracked by the proximity system
struct Proximity {
    float threshold_distance;
    NLOHMANN_DEFINE_TYPE_INTRUSIVE(Proximity, threshold_distance);
};

// Assigned by the proximity system when the enemy is within its threshold (defined by Proximity)
struct Nearby {};

struct Nearest {};

// Stucture to store collision information
struct Collision {
    // Note, the first object is stored in the ECS container.entities
    Entity other;  // the second object involved in the collision

    Collision() : other(0) {}

    Collision(Entity a_other) : other(a_other) {}

    NLOHMANN_DEFINE_TYPE_INTRUSIVE(Collision, other);
};

// inventory holds items and amounts
// TODO: This approach doesn't support more than one stack of any given item
struct Inventory {
    size_t max_stacks;
    size_t used_stacks;
    std::unordered_map<ItemType, int> items;
    NLOHMANN_DEFINE_TYPE_INTRUSIVE(Inventory, max_stacks, used_stacks, items);
};

struct Item {
    ItemType type;
    int count = 1;
    NLOHMANN_DEFINE_TYPE_INTRUSIVE(Item, type, count);
};

struct Transform {
    vec2 position;
    float rotation;
    vec2 scale;
    Entity parent;
    std::vector<Entity> children;

    Transform(vec2 a_position = vec2(0.f), float a_rotation = 0.f, vec2 a_scale = vec2(1.f)) :
        position(a_position),
        rotation(a_rotation),
        scale(a_scale),
        parent(0),
        children(0) {}

    Transform(const Entity& self, const Entity& a_parent, vec2 a_position, float a_rotation, vec2 a_scale,
              Transform& pt) :
        position(a_position),
        rotation(a_rotation),
        scale(a_scale),
        parent(a_parent),
        children(0) {
        if (parent) {
            pt.children.push_back(self);
        }
    }

    operator std::string() const {
        return format("[Transform[position=(%.2f, %.2f), rotation=%.4f, scale=(%.4f, %.4f)]]", position.x, position.y,
                      rotation, scale.x, scale.y);
    };

    NLOHMANN_DEFINE_TYPE_INTRUSIVE(Transform, position, rotation, scale, parent, children);
};

// All data relevant to the shape and motion of entities
struct Motion {
    vec2 velocity = {0, 0};

    Motion(vec2 a_velocity = vec2(0.f)) : velocity(a_velocity) {}

    NLOHMANN_DEFINE_TYPE_INTRUSIVE(Motion, velocity);
};

enum CollisionType { MOVEMENT, ATTACK };

NLOHMANN_JSON_SERIALIZE_ENUM(CollisionType, {{MOVEMENT, "MOVEMENT"}, {ATTACK, "ATTACK"}});

struct AABB {
    vec2 top_left = {-HITBOX_WIDTH, HITBOX_HEIGHT};
    vec2 top_right = {HITBOX_WIDTH, HITBOX_HEIGHT};
    vec2 bottom_left = {-HITBOX_WIDTH, -HITBOX_HEIGHT};
    vec2 bottom_right = {HITBOX_WIDTH, -HITBOX_HEIGHT};
    bool block_movement = true;

    AABB(float top_y = HITBOX_HEIGHT, float bot_y = HITBOX_HEIGHT, float top_x = HITBOX_WIDTH,
         float bot_x = HITBOX_WIDTH) :
        top_left({-top_x, top_y}),
        top_right({top_x, top_y}),
        bottom_left({-bot_x, -bot_y}),
        bottom_right({bot_x, -bot_y}) {}

    explicit AABB(vec2 texture_size, bool blocks_movement = true) : block_movement(blocks_movement) {
        const vec2 half_size = glm::abs(texture_size) * 0.5f;
        top_left = {-half_size.x, half_size.y};
        top_right = {half_size.x, half_size.y};
        bottom_left = {-half_size.x, -half_size.y};
        bottom_right = {half_size.x, -half_size.y};
    }

    AABB(vec2 tl, vec2 tr, vec2 bl, vec2 br) : top_left(tl), top_right(tr), bottom_left(bl), bottom_right(br) {}

    NLOHMANN_DEFINE_TYPE_INTRUSIVE(AABB, top_left, top_right, bottom_left, bottom_right, block_movement);
};

struct Triangle {
    std::array<vec2, 3> points;

    Triangle(std::array<vec2, 3> p = {}) : points(p) {}

    NLOHMANN_DEFINE_TYPE_INTRUSIVE(Triangle, points);
};

struct TriangleMesh {
    std::vector<Triangle> trigs;

    TriangleMesh(std::vector<Triangle> t = {}) : trigs(t) {}

    NLOHMANN_DEFINE_TYPE_INTRUSIVE(TriangleMesh, trigs);
};

// struct holds all related collisionbound(s) of the entity
struct Collider {
    AABB box;
    std::unordered_map<CollisionType, TriangleMesh> mesh_bounds;

    Collider(AABB b = {}, std::unordered_map<CollisionType, TriangleMesh> mb = {}) : box(b), mesh_bounds(mb) {}

    NLOHMANN_DEFINE_TYPE_INTRUSIVE(Collider, box, mesh_bounds);
};

struct DebugMesh {};

// Keyframe struct which stores how basic attributes should be interpolated to
struct Keyframe {
    float time;
    // Change in position (not actual location)
    // Change in scale (vec2(1.f) is the base)
    // Change in rotation
    Transform transform;
    // EXACT color transition (not offset)
    vec4 color;
    // Blending function
    EasingFunction* func;

    Keyframe(float a_time, vec2 a_position, float a_rotation, vec2 a_scale, vec4 a_color = vec4(1.f),
             EasingFunction* a_func = &EasingFunctions::linear) :
        time(a_time),
        transform(a_position, a_rotation, a_scale),
        color(a_color),
        func(a_func) {}

    Keyframe(float a_time = 0.f, const Transform& a_transform = Transform(), vec4 a_color = vec4(1.f),
             EasingFunction* a_func = &EasingFunctions::linear) :
        time(a_time),
        transform(a_transform),
        color(a_color),
        func(a_func) {}

    operator std::string() const {
        return format("[Keyframe[time=%.2f, transform: %s, color=(%.2f, %.2f, %.2f, %.2f)]]", time,
                      std::string(transform), color.r, color.g, color.b, color.a);
    }
};

// Tween component which all stores keyframes
// The first keyframe defines the initial state
struct Tween {
    bool destroy_on_complete;
    bool loop;
    float timer;
    int index;
    Keyframe curr_state;
    std::vector<Keyframe> keyframes;

    Tween(bool a_destroy_on_complete = true, const std::vector<Keyframe>& a_keyframes = {Keyframe()},
          bool a_loop = false) :
        destroy_on_complete(a_destroy_on_complete),
        loop(a_loop),
        timer(0.f),
        index(1),
        curr_state(a_keyframes[0]),
        keyframes(a_keyframes) {};
};

// A tween effect applied on death
struct DeathTween {
    std::vector<Keyframe> frames = {};
};

struct Sprite {
    LayerType layer;
    int channel;  // different animation track
    int frame;    // frame in the animation

    glm::vec2 anchor;  // where the texture is anchored to the position of the entity
    Texture texture;
};

struct Outline {
    float size;
    vec4 color;
};

// TODO: Perry - will expand to different types of notifications once needed
// Right now just supporting basic item pick ups
struct Notification {
    std::string text;
    std::string texture_name;
    float display_duration;  // duration of notification staying opaque
    float fade_duration;     // duration of notification fading

    // TODO(Jeanette): after Blake has linked the sprites with the tool items, need to change the following assume
    Notification(const std::string& a_text) :
        text(a_text),
        texture_name(a_text),  // assuming right now that item name same as texture name
        display_duration(NOTIFICATION_OPAQUE_DURATION),
        fade_duration(NOTIFICATION_FADE_DURATION) {}

    Notification(const std::string& a_text, const std::string& a_texture_name) :
        text(a_text),
        texture_name(a_texture_name),
        display_duration(NOTIFICATION_OPAQUE_DURATION),
        fade_duration(NOTIFICATION_FADE_DURATION) {}
};

struct Animate {
    bool loop;
    float timer;
    float interval;  // In milliseconds

    Animate() : loop(false), timer(1000), interval(1000) {}

    Animate(float a_interval, bool a_loop) : loop(a_loop), timer(a_interval), interval(a_interval) {}
};

struct Footstep {
    std::string sound_group_id;
    float frequency_ms;
    float timer_ms;
    float volume;

    Footstep(std::string a_id = "", float a_frequency = 333.f, float a_volume = 0.2f) :
        sound_group_id(a_id),
        frequency_ms(a_frequency),
        timer_ms(a_frequency),
        volume(a_volume) {}
};

struct AIContext {
    Entity entity;
    Creature& creature;
    const Transform& transform;
    Motion& motion;
    const vec2& player_pos;
    float dist_to_player;
    float elapsed_ms;
};

using AIUpdate = std::function<void(AIContext&)>;

// Puzzle-related components
struct MusicMemoryController {
    bool is_activated;
    bool is_completed;
    int solve_state;
    int solve_stage;
    float play_sound_timer;
    int play_sound_idx;
    std::vector<int> correct_sequence;
    std::vector<Entity> children;

    MusicMemoryController() :
        is_activated(false),
        is_completed(false),
        solve_state(0),
        solve_stage(1),
        play_sound_timer(0),
        play_sound_idx(0),
        correct_sequence({}),
        children({}) {}

    MusicMemoryController(int length) :
        is_activated(false),
        is_completed(false),
        solve_state(0),
        solve_stage(1),
        play_sound_timer(0),
        play_sound_idx(0),
        correct_sequence(length),
        children({}) {}

    NLOHMANN_DEFINE_TYPE_INTRUSIVE(MusicMemoryController, is_activated, is_completed, solve_state, solve_stage,
                                   play_sound_timer, play_sound_idx, correct_sequence, children);
};

struct MusicMemoryBlock {
    int id;

    MusicMemoryBlock(int a_id = 0) : id(a_id) {}

    NLOHMANN_DEFINE_TYPE_INTRUSIVE(MusicMemoryBlock, id);
};

struct Saveable {};

using ModelMatrix = glm::mat3;
