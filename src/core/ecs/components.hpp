#pragma once
#include <functional>
#include <glm/vec2.hpp>
#include <glm/vec3.hpp>
#include <glm/vec4.hpp>
#include <string>
#include <vector>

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
    // Note, the first object is stored in the ECS container.entities
    Entity other;  // the second object involved in the collision

    Collision(Entity& other) {
        this->other = other;
    };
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

// All data relevant to the shape and motion of entities
struct Motion {
    vec2 position = {0, 0};
    float angle = 0;
    vec2 velocity = {0, 0};
    vec2 scale = {10, 10};

    Motion(vec2 position = vec2(0.f), float angle = 0.f,
           vec2 velocity = vec2(0.f), vec2 scale = vec2(1.f))
        : position(position), angle(angle), velocity(velocity), scale(scale) {}
};

struct AABB {
    // TODO: Default unit pixel not hardcoded
    vec2 top_left = {-16.f, 16.f};
    vec2 top_right = {16.f, 16.f};
    vec2 bottom_left = {-16.f, -16.f};
    vec2 bottom_right = {16.f, -16.f};
};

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
