#pragma once
#include <functional>
#include <vector>

#include "core/common.hpp"
#include "core/format.hpp"
#include "core/pch.hpp"
#include "core/randomizer.hpp"
#include "entity.hpp"
#include "render/layers.hpp"
#include "render/texture.hpp"
#include "systems/creatures/creature_constants.hpp"
#include "tween/easing_functions.hpp"

using glm::vec2;
using glm::vec3;
using glm::vec4;

enum class CreatureState : char { IDLE, WALK, ATTACK, DEAD, COUNT };
enum class CollisionType : char { MOVEMENT, ATTACK, COUNT };

using CreatureType = std::string;
enum class CreatureBehavior : char { PASSIVE, NEUTRAL, HOSTILE, COUNT };
using ItemType = std::string;

// The item required and the quantity required
using CraftingEntry = std::pair<ItemType, int>;

// Countdown timers for creature actions and states
struct CreatureTimer {
    float wander_cooldown = 0.f;           // time until next wander action can be taken
    float attack_cooldown = 0.f;           // time until next attack can be made
    float hit_timer = 0.f;                 // time until the creature applies damage
    float attack_timer = 0.f;              // time until attack state wears off
    float deaggro_timer = 0.f;             // time until the creature deaggros
    float detrigger_timer = 0.f;           // time until the creature detriggers
    float stuck_timer = STUCK_TIME_LIMIT;  // time the creature has been stuck in the same position (not moving enough)
                                           // before we consider it stuck
};

struct CreaturePathfind {
    float pathfind_period;
    float timer;
    i16vec2 chosen_pos;
    std::vector<i16vec2> path;

    CreaturePathfind(float a_pathfind_period = 333.333) :
        pathfind_period(a_pathfind_period),
        timer(a_pathfind_period),
        chosen_pos(),
        path() {}
};

// NPCs like bunnies, Yeti, wolves
struct Creature {
    CreatureType type = "BUNNY";
    vec2 target_position = {0, 0};

    float speed = 0.f;
    float detection_radius = 0.f;
    float attack_range = 1.f;
    int attack_damage = 1;

    CreatureState state = CreatureState::IDLE;
    bool is_aggro = false;
    bool is_triggered = false;

    vec2 last_position = {0, 0};
    CreatureTimer timers;
    CreaturePathfind pathfind;
};

// used for Entities that cause damage
struct Deadly {
    Entity owner;
    int damage = 0;
    std::vector<ItemType> allowed_items;
    std::vector<CreatureType> allowed_creatures;
    bool damage_player = false;
    bool contact_only = false;
    Entity contact_entity;
    float contact_cooldown_ms = 0.f;
    float contact_timer_ms = 0.f;
};

struct Lifespan {
    float ms = 0.f;
};

// used for Entities that can die
struct Health {
    int hp = 0;
    int max_hp = 0;

    Health() : hp(0), max_hp(0) {}

    Health(int a_hp) : hp(a_hp), max_hp(a_hp) {}

    Health(int a_hp, int a_max_hp) : hp(a_hp), max_hp(a_max_hp) {}
};

struct Vitals {
    int hunger = -1;
    float hunger_timer_ms = 1000 * 90.f;
    float hunger_decay_time_ms = 1000 * 90.f;
    int thirst = -1;
    float thirst_timer_ms = 1000 * 60.f;
    float thirst_decay_time_ms = 1000 * 60.f;
    float health_regen_timer_ms = 0.f;

    Vitals() = default;

    Vitals(int a_hunger, int a_thirst) : hunger(a_hunger), thirst(a_thirst) {}

    Vitals(int a_hunger, float a_hunger_decay_time_ms, int a_thirst, float a_thirst_decay_time_ms) :
        hunger(a_hunger),
        hunger_timer_ms(a_hunger_decay_time_ms),
        hunger_decay_time_ms(a_hunger_decay_time_ms),
        thirst(a_thirst),
        thirst_timer_ms(a_thirst_decay_time_ms),
        thirst_decay_time_ms(a_thirst_decay_time_ms),
        health_regen_timer_ms(0.f) {}
};

// Entities that can be interacted with by the player
struct Interactable {
    std::vector<ItemType> a_requisites;

    Interactable(const std::vector<ItemType>& requisites = {}) : a_requisites(requisites) {}
};

struct Interacted {};

struct Hint {};

// Entities with this component will be tracked by the proximity system
struct Proximity {
    float threshold_distance = 0.f;
};

// Assigned by the proximity system when the enemy is within its threshold (defined by Proximity)
struct Nearby {};

struct Nearest {};

struct CutsceneEntity {};

// Stucture to store collision information
struct Collision {
    // Note, the first object is stored in the ECS container.entities
    CollisionType type;
    Entity other;  // the second object involved in the collision

    Collision() : type(CollisionType::MOVEMENT), other(0) {}

    Collision(CollisionType a_type, Entity a_other) : type(a_type), other(a_other) {}
};

// inventory holds items and amounts
// TODO(Leave): This approach doesn't support more than one stack of any given item
struct Inventory {
    size_t max_stacks = 0;
    size_t used_stacks = 0;
    std::unordered_map<ItemType, int> items;
};

struct Item {
    ItemType type = "TWIG";
    int count = 1;
};

struct ResourceNode {
    ItemType type = "TREE";
};

struct GroundNode {
    ItemType type = "TREE";
};

struct Decoration {};

struct NoteItem {
    std::string note_name;
};

struct Transform {
    vec2 position = {0, 0};
    float rotation = 0.f;
    vec2 scale = {0, 0};
    Entity parent = Entity(0);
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
};

// All data relevant to the shape and motion of entities
struct Motion {
    vec2 velocity = {0, 0};
    float angular_velocity = 0.f;
    vec2 acceleration = {0, 0};

    Motion(vec2 a_velocity = vec2(0.f), float a_angular_velocity = 0.f, vec2 a_acceleration = vec2(0.f)) :
        velocity(a_velocity),
        angular_velocity(a_angular_velocity),
        acceleration(a_acceleration) {}
};

struct AABB {
    vec2 top_left = {-HITBOX_WIDTH, HITBOX_HEIGHT};
    vec2 top_right = {HITBOX_WIDTH, HITBOX_HEIGHT};
    vec2 bottom_left = {-HITBOX_WIDTH, -HITBOX_HEIGHT};
    vec2 bottom_right = {HITBOX_WIDTH, -HITBOX_HEIGHT};
    bool block_movement = true;
    vec2 offset = {0.f, 0.f};

    AABB(float top_y = HITBOX_HEIGHT, float bot_y = HITBOX_HEIGHT, float top_x = HITBOX_WIDTH,
         float bot_x = HITBOX_WIDTH, vec2 off = {0.f, 0.f}) :
        top_left({-top_x + off.x, top_y + off.y}),
        top_right({top_x + off.x, top_y + off.y}),
        bottom_left({-bot_x + off.x, -bot_y + off.y}),
        bottom_right({bot_x + off.x, -bot_y + off.y}),
        offset(off) {}

    explicit AABB(vec2 texture_size, bool blocks_movement = true, vec2 off = {0.f, 0.f}) :
        block_movement(blocks_movement),
        offset(off) {
        const vec2 half_size = abs(texture_size) * 0.5f;
        top_left = {-half_size.x + off.x, half_size.y + off.y};
        top_right = {half_size.x + off.x, half_size.y + off.y};
        bottom_left = {-half_size.x + off.x, -half_size.y + off.y};
        bottom_right = {half_size.x + off.x, -half_size.y + off.y};
    }

    AABB(vec2 tl, vec2 tr, vec2 bl, vec2 br, vec2 off = {0.f, 0.f}) :
        top_left(tl),
        top_right(tr),
        bottom_left(bl),
        bottom_right(br),
        offset(off) {}

    AABB operator*(const vec2& scale) const {
        return AABB(top_left * scale, top_right * scale, bottom_left * scale, bottom_right * scale, offset * scale);
    }
};

struct Triangle {
    std::array<vec2, 3> points;

    Triangle(std::array<vec2, 3> p = {}) : points(p) {}
};

struct TriangleMesh {
    std::string mesh_name;
    std::string texture_path;
    vec2 offset;
    AABB box;
    std::vector<Triangle> trigs;

    TriangleMesh(std::vector<Triangle> t = {}, std::string m_name = "", std::string t_path = "",
                 vec2 off = {0.f, 0.f}) :
        mesh_name(m_name),
        texture_path(t_path),
        offset(off),
        trigs(t) {}
};

// TODO(Leave)(Alex): Generalize AABB into triangle mesh
// struct holds all related collisionbound(s) of the entity
struct Collider {
    AABB box;
    std::unordered_map<CollisionType, TriangleMesh> mesh_bounds;
    bool is_debug;  // To help save my poor ass computer's performance, don't check collision if this is true

    Collider(AABB b = {}, std::unordered_map<CollisionType, TriangleMesh> mb = {}, bool debug = false) :
        box(b),
        mesh_bounds(mb),
        is_debug(debug) {}
};

struct DebugMesh {};

// Keyframe struct which stores how basic attributes should be interpolated to
struct Keyframe {
    // Blending function
    EasingType func;
    float time;
    // Change in world position (not actual location)
    vec2 position;
    // Change in local rotation
    float rotation;
    // Change in local scale (vec2(1.f) is the base)
    vec2 scale;
    mat3 pre_model;
    mat3 post_model;
    // EXACT color transition (not offset)
    vec4 color;
    vec2 rotation_anchor;
    vec2 scale_anchor;

    Keyframe(float a_time, vec2 a_position, float a_rotation, vec2 a_scale, vec4 a_color = vec4(1.f),
             EasingType a_func = EasingType::LINEAR, vec2 a_rotation_anchor = vec2(0.f),
             vec2 a_scale_anchor = vec2(0.f)) :
        func(a_func),
        time(a_time),
        position(a_position),
        rotation(a_rotation),
        scale(a_scale),
        pre_model({{scale.x * glm::cos(rotation), -scale.y * glm::sin(rotation), 0.f},
                   {scale.x * glm::sin(rotation), scale.y * glm::cos(rotation), 0.f},
                   {0.f, 0.f, 1.f}}),
        post_model({{1.f, 0.f, 0.f}, {0.f, 1.f, 0.f}, {position, 1.f}}),
        color(a_color),
        rotation_anchor(a_rotation_anchor),
        scale_anchor(a_scale_anchor) {}

    Keyframe() :
        func(EasingType::LINEAR),
        time(0.f),
        position(vec2(0.f)),
        rotation(0.f),
        scale(vec2(1.f)),
        pre_model(1.f),
        post_model(1.f),
        color(vec4(1.f)),
        rotation_anchor(vec2(0.f)),
        scale_anchor(vec2(0.f)) {}

    operator std::string() const {
        return format("[Keyframe[time=%.2f, transform: %s | %s, color=(%.2f, %.2f, %.2f, %.2f)]]", time,
                      glm::to_string(pre_model), glm::to_string(post_model), color.r, color.g, color.b, color.a);
    }
};

struct Text {
    LayerType layer;
    vec4 color;
    std::string font_name;
    std::string data;

    operator std::string() const {
        return data;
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

struct Notification {
    std::string text;
    std::string texture_name;
    float display_duration;  // duration of notification staying opaque
    float fade_duration;     // duration of notification fading

    Notification() = default;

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

struct AnimateItem {
    bool loop;
    bool pop_when_complete;
    bool propagate_frame;
    float interval;  // In milliseconds
    Texture texture;
    int channel;
    int frame;

    AnimateItem() = default;

    AnimateItem(bool a_loop, bool a_pop_when_complete, bool a_propagate_frame, float a_interval, Texture a_texture,
                int a_channel, int a_frame) :
        loop(a_loop),
        pop_when_complete(a_pop_when_complete),
        propagate_frame(a_propagate_frame),
        interval(a_interval),
        texture(std::move(a_texture)),
        channel(a_channel),
        frame(a_frame) {}
};

struct Animate {
    float timer = 0.f;
    std::vector<AnimateItem> item_stack;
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
    Transform& transform;
    Motion& motion;
    const vec2& player_pos;
    float dist_to_player;
    float elapsed_ms;
};

using AIUpdate = std::function<void(AIContext&)>;

// marks something (creature or node) as something
// that needs to be removed to progress a puzzle
struct ObjectiveTarget {
    int controller_id;

    ObjectiveTarget(int controller_id = 0) : controller_id(controller_id) {}
};

// Puzzle-related components
struct MusicMemoryController {
    bool is_activated;
    int solve_state;
    int solve_stage;
    float play_sound_timer;
    int play_sound_idx;
    std::vector<int> correct_sequence;
    std::vector<Entity> children;

    MusicMemoryController() :
        is_activated(false),
        solve_state(0),
        solve_stage(1),
        play_sound_timer(0),
        play_sound_idx(0),
        correct_sequence({}),
        children({}) {}

    MusicMemoryController(int length) :
        is_activated(false),
        solve_state(0),
        solve_stage(1),
        play_sound_timer(0),
        play_sound_idx(0),
        correct_sequence(length),
        children({}) {}
};

struct MoonPuzzleController {
    bool is_activated;
    bool alt_state;
    int stage;
    // not useful for puzzle itself but may help with any systems trying to determine puzzle progress
    int final_stage;
    int controller_id;
    int max_spawn;
    int spawned_amount;
    float spawn_interval;
    float spawn_timer;
    std::vector<Entity> children;
    std::vector<Entity> indicators;

    MoonPuzzleController(int stage = 0, int fs = 6, int max_spawn = 20, float spawn_interval = 125.f,
                         int a_controller_id = 0) :
        is_activated(false),
        alt_state(false),
        stage(stage),
        final_stage(fs),
        max_spawn(max_spawn),
        spawned_amount(0),
        spawn_interval(spawn_interval),
        spawn_timer(0),
        children({}),
        indicators({}) {
        if (a_controller_id != 0) {
            controller_id = a_controller_id;
        } else {
            controller_id = Randomizer::get_instance()->get_random_int(-INT_MAX, INT_MAX);
        }
    }
};

struct MazeController {
    bool is_activated;
    bool completed;
    std::vector<Entity> children;
    std::vector<Entity> walls;
    std::string maze_name;
    int enemy_count;
    std::string enemy_type;
    int controller_id;

    MazeController(bool is_a = false, bool c = false, std::vector<Entity> chil = {}, std::vector<Entity> w = {},
                   std::string name = "", int e_c = 8, std::string enemy = "SKELETON", int a_controller_id = 0) :
        is_activated(is_a),
        completed(c),
        children(chil),
        walls(w),
        maze_name(name),
        enemy_count(e_c),
        enemy_type(enemy),
        controller_id(a_controller_id) {
        if (controller_id == 0) {
            controller_id = Randomizer::get_instance()->get_random_int(-INT_MAX, INT_MAX);
        }
    }
};

struct MazeBlock {};

struct FlashlightController {
    std::vector<Entity> children;
};

struct MusicMemoryBlock {
    int id;

    MusicMemoryBlock(int a_id = 0) : id(a_id) {}
};

struct MoonPuzzleBlock {
    int stage;

    MoonPuzzleBlock(int stage = 0) : stage(stage) {}
};

struct FlashlightBlock {};

struct DropEntry {
    ItemType item;
    int min = 1;
    int max = 1;
    float chance = 1.0f;
};

struct LootTable {
    std::vector<DropEntry> drops;
};

using ParticleType = std::string;

// NOTE: RANGE FIELDS CAN'T BE NEGATIVE
struct ParticleSpawnParams {
    std::optional<vec2> direction;

    std::optional<float> offset_forward;  // forward and back in direction vector
    std::optional<float> offset_forward_range;

    std::optional<float> offset_lateral;  // side-to-side in direction vector
    std::optional<float> offset_lateral_range;

    std::optional<int> particles_per_second;
    std::optional<vec2> spawn_offset;
};

struct ParticleGenerator {
    ParticleType type;
    float spawn_rate;                  // in milliseconds
    float timer;                       // in milliseconds
    float lifetime;                    // lifetime of the generator, not used if generator_lifetime == 0 in definition
    ParticleSpawnParams spawn_params;  // overrides spawn params in particle definition
    bool is_active;                    // whether this generator should spawn particles

    ParticleGenerator(ParticleType a_type = "LEAF", const ParticleSpawnParams& a_spawn_params = {},
                      bool a_is_active = true) :
        type(a_type),
        spawn_rate(0.f),
        timer(0.f),
        lifetime(0.f),
        spawn_params(a_spawn_params),
        is_active(a_is_active) {}
};

struct ParticleGeneratorGroup {
    std::vector<ParticleGenerator> generators;
};

struct EndTween {
    std::string type = "";
    float duration = 0.f;
};

struct Particle {
    vec4 color;
    float life;
    EndTween end_tween;

    Particle(vec4 a_color = vec4(1.f), float a_life = 1000.f, EndTween a_end_tween = EndTween()) :
        color(a_color),
        life(a_life),
        end_tween(a_end_tween) {}
};

struct Repairable {
    std::vector<ItemType> prereq_items;
    std::vector<CraftingEntry> requirements;
    float interaction_radius = 10.f;
    std::string label;
    bool repaired = false;

    Repairable(std::vector<CraftingEntry> reqs = {}, std::string l = "", float i_r = 10.f, bool r = false,
               std::vector<ItemType> pre_req_items = {}) :
        requirements(reqs),
        interaction_radius(i_r),
        label(l),
        repaired(r),
        prereq_items(pre_req_items) {}
};

struct Saveable {};

// Map tiles that are grouped by instance_key for y-sorted rendering
struct MapSortable {
    std::string instance_key;
    float bottom_y;
};

using ModelMatrix = glm::mat3;

struct RepairableTile {
    Texture rg_text;
    Texture broken_text;
    bool is_collidable;
    AABB box;

    RepairableTile(Texture text = {}, Texture broken_text = {}, bool collidable = true, AABB aabb = {}) :
        rg_text(text),
        broken_text(broken_text),
        is_collidable(collidable),
        box(aabb) {}
};

struct RepairableStruct {
    std::vector<Entity> repair_tiles;
    bool completed = false;

    RepairableStruct(std::vector<Entity> tiles = {}) : repair_tiles(tiles) {}
};

struct NPC {
    std::string name;
};

struct FinishedPuzzle {};

struct StaticTransform {
    mat3 model_matrix;
};

struct MapRegion {
    float left_bound;
    float right_bound;
    float up_bound;
    float down_bound;

    MapRegion(float l, float r, float u, float d) : left_bound(l), right_bound(r), up_bound(u), down_bound(d) {}
};

struct Maze {
    int entrance_dir;
    int exit_dir;
    std::unordered_map<vec2, bool> tile_state;
    std::vector<MapRegion> map_regions;
    int enemy_count;
    std::string enemy_type;

    Maze(int en_dir = 0, int ex_dir = 0, std::unordered_map<vec2, bool> ts = {}, std::vector<MapRegion> mr = {},
         int e_c = 8, std::string enemy = "SKELETON") :
        entrance_dir(en_dir),
        exit_dir(ex_dir),
        tile_state(ts),
        map_regions(mr),
        enemy_count(e_c),
        enemy_type(enemy) {}
};

struct PlayerAttacked {};

struct Chest {};

struct Reusable {};

struct WaterSource {};

struct IFrame {
    float duration;

    IFrame(float d = 0.f) : duration(d) {}
};
