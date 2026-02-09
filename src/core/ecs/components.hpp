#pragma once
#include <functional>
#include <glm/vec2.hpp>
#include <glm/vec3.hpp>
#include <glm/vec4.hpp>
#include <string>
#include <vector>
#include <map>

#include "entity.hpp"
#include "item_definitions.hpp"
#include "render/transform.hpp"
#include "tween/easing_functions.hpp"
#include "tween/keyframe.hpp"
using glm::vec2;
using glm::vec3;
using glm::vec4;

// Tile component
struct Tile {
    int type;
    // vec2 position = {0, 0};
    bool is_walkable;
    vec3 color;
};

struct Tree {};

enum class Creature_State {
    IDLE = 0,
    WANDERING = 1,
    ATTACKING = 2,
    CHASING = 3
};

// NPCs like bunnies, Yeti, wolves
struct Creature {
    int Type;
    vec2 position = {0, 0};
    vec2 targetPosition = {0, 0};

    int health;
    float speed;
    int damage;

    float detectionRadius;
    float attackRadius = 1.0f;
    float wanderCooldown = 0.0f;

    Creature_State state = Creature_State::IDLE;
};

struct Player {
    vec2 position = {0, 0};
    int health;
};

// used for Entities that cause damage
struct Deadly {};

// Entities that can be interacted with by the player
struct Interactable {
    bool nearby;
    std::vector<ItemType> requisites;

    Interactable(const std::vector<ItemType>& requisites = {})
        : nearby(false), requisites(requisites) {}
};

struct Placeable {};

// Stucture to store collision information
struct Collision {
    std::map<float, Entity> collided_with; // the entities that were detected to collde with this entity
    float current_depth = 0; // currently unused, this represents the 'degree of distance' that the entity has hit; intended to be updated after a resolution, so that resolutions beyond this depth are marked as ones unlikely to occur for htat frame, and are cancelled
    bool resolved; // also currently unused, and may be removed in the future, but could be used to prevent future collision checks from working with this entity for this frame

    Collision() {
        collided_with = {};
        resolved = false;
    }
};

// for foods
struct Eatable {};

// inventory holds items and amounts
// TODO: This approach doesn't support more than one stack of any given item
struct Inventory {
    size_t max_stacks;
    size_t used_stacks;
    std::unordered_map<ItemType, int> items;
};

struct Item {
    ItemType type;
};

//// All data relevant to the shape and motion of entities
//struct Motion {
//    struct Transform transform;
//    vec2  velocity = { 0, 0 };
//    vec2 angular = {0, 0};
//    Motion* previous = nullptr;
//};

// i am keeping this as *legacy* code
// so that it does break every other system that used motion
// but going forward, please switch from motion
// as it is deprecated
// i want to separate position from movement
struct Motion {
    vec2 position = {0, 0};
    float angle = 0;
    vec2 velocity = {0, 0};
    vec2 scale = {10, 10};

    Motion(vec2 position = vec2(0.f), float angle = 0.f,
           vec2 velocity = vec2(0.f), vec2 scale = vec2(1.f))
        : position(position), angle(angle), velocity(velocity), scale(scale) {}
};


// placeholder for future collision resolution
struct Force {

};

// this describes the
// size, location and orientation of the object
// but doesn't include movement information
struct WorldObject {
    vec2 position;
    vec2 size;
    vec2 img_scale;
    float angle;
    WorldObject* previous; // previous frame information
    float mass;

    // please do not manually set "nested" to true when creating this struct
    WorldObject(vec2 pos = vec2(0, 0), vec2 s = vec2(0, 0), vec2 is = vec2(0,0), float a = 0, float m = 1.f, bool nested = false)
        : position(pos), size(s), img_scale(is), angle(a), mass(m) {
        if (!nested) {
            WorldObject clone = WorldObject{pos, s, is, a, m, true};
            previous = &clone;
        } else {
            previous = nullptr;
        }
    };
};

// this strictly describes the movement of an object
// but not where it is
struct Movement {
    vec2 velocity;
    float angular_v;
    vec2 accel_v;
    float accel_a;
    Movement* previous; // previous frame information

    Movement(vec2 vel = vec2(0, 0), float ang = 0,
             vec2 a_v = vec2(0, 0), float a_a = 0)
        : velocity(vel), angular_v(ang), accel_v(a_v), accel_a(a_a) {
        previous = nullptr;
          };
};

// Dictates which objects can collide with what
struct CollisionFilter {
    int layer;
    std::vector<int> collides_with;

    CollisionFilter(int l = 0, std::vector<int> cw = {}) : layer(l), collides_with(cw) {};
};

// For AABB
// separate struct allows minimal/no recalculation
// for objects that aren't moving
struct BoundingBox {
    float top;
    float bottom;
    float left;
    float right;
    std::vector<unsigned int> regions; // denotes the regions this box is in

    BoundingBox(float t = 0.0f, float b = 0.0f, float l = 0.0f, float r = 0.0f)
        : top(t), bottom(b), left(l), right(r) {
        regions = std::vector<unsigned int>();
    };
};

// represents a portion of the world
struct WorldRegion {
    unsigned int region_id;
    vec2 region_coords = {0, 0}; // location in world_region index
    float top;
    float bottom;
    float left;
    float right;
    std::vector<Entity> contained; // every entity spanned by this space
    
    WorldRegion(unsigned int id = 0, vec2 coords = vec2(0, 0), float t = 0.0f, float b = 0.0f, float l = 0.0f, float r = 0.0f)
        : region_id(id),
          region_coords(coords),
          top(t),
          bottom(b),
          left(l),
          right(r) {
        contained = std::vector<Entity>();
    };
};

// easier way to determine
// which kind of entity you are working with 
// unused for now
//struct EntityTags {
//    std::vector<std::string> tags;
//
//};

// Projectile from Player to Creatures, or Creatures to Player (mainly)
struct Projectile {
    int damage;
};

// Data structure for toggling debug mode
struct Debug {
    bool in_debug_mode = 0;
    bool in_freeze_mode = 0;
};

extern Debug debugging;

// A struct to refer to debugging graphics in the ECS
struct DebugComponent {
    // Note, an empty struct has size 1
};

// Tween component which all stores keyframes
// The first keyframe defines the initial state
struct Tween {
    bool destroy_on_complete;
    float timer;
    int index;
    Keyframe curr_state;
    std::vector<Keyframe> keyframes;

    Tween(bool destroy_on_complete = true,
          const std::vector<Keyframe>& keyframes = {Keyframe()})
        : destroy_on_complete(destroy_on_complete),
          timer(0.f),
          index(1),
          curr_state(keyframes[0]),
          keyframes(keyframes) {};
};

// Single Vertex Buffer element for non-textured meshes (coloured.vs.glsl &
// chicken.vs.glsl)
struct ColoredVertex {
    vec3 position;
    vec3 color;
};

// Single Vertex Buffer element for textured sprites (textured.vs.glsl)
struct TexturedVertex {
    vec3 position;
    vec2 texcoord;
};

// Mesh datastructure for storing vertex and index buffers
struct Mesh {
    static bool loadFromOBJFile(std::string obj_path,
                                std::vector<ColoredVertex>& out_vertices,
                                std::vector<uint16_t>& out_vertex_indices,
                                vec2& out_size);
    vec2 original_size = {1, 1};
    std::vector<ColoredVertex> vertices;
    std::vector<uint16_t> vertex_indices;
};

enum class TileType { WATER, GRASS, SAND, SNOW, JUNGLE, DIRT, WOOD };

enum class Creature_Types {
    BUNNIES = 0,
    YETI = 1,
    WOLFS = 2,
    BAT = 3,
    SLIME = 4,
    BUTTERFLY = 5
};

const std::vector<Tile> tile_list = {
    {(int)TileType::WATER, false, {0, 183, 239}},
    {(int)TileType::GRASS, true, {34, 177, 76}},
    {(int)TileType::SAND, true, {0xff, 0xf2, 0x9c}}};
