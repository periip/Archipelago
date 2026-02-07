#pragma once
#include <functional>
#include <glm/vec2.hpp>
#include <glm/vec3.hpp>
#include <glm/vec4.hpp>
#include <string>
#include <unordered_map>
#include <vector>

#include "../ext/stb_image/stb_image.h"
#include "entity.hpp"
#include "render/layers.hpp"
#include "render/texture.hpp"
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
    vec2 targetPosition = {0,0};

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

// for raw materials like woods, stones, Cannot directly be used
struct Collectable {
    int Type;
};

// tools player can directly use, or place down
struct Item {
    bool isCraftable;
    bool isPlaceable;  // e.g. campfire, bed, etc.
    int quantity;
    std::vector<Collectable>
        Recipe;  // list of Collectable Types needed to craft this item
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

enum class Tile_Types {
    WATER = 0,
    GRASS = 1,
    SNOW = 2,
    JUNGLE = 3,
    SAND = 4,
    DIRT = 5,
    WOOD = 6
};

enum class Creature_Types {
    BUNNIES = 0,
    YETI = 1,
    WOLFS = 2,
    BAT = 3,
    SLIME = 4,
    BUTTERFLY = 5
};



enum class Collectable_Types { WOOD = 0, STONE = 1, IRON = 2, BERRY = 3 };

const std::vector<Tile> tile_list = {
    {(int)Tile_Types::WATER, false, {0, 183, 239}},
    {(int)Tile_Types::GRASS, true, {34, 177, 76}},
};
