#pragma once
#include <glm/matrix.hpp>
#include <glm/vec3.hpp>
#include <glm/vec4.hpp>
#include <vector>

#include "entity.hpp"
#include "item_definitions.hpp"
#include "render/layers.hpp"
#include "render/texture.hpp"
#include "tween/keyframe.hpp"

// Tile component
struct Tile {
    int type;
    // vec2 position = {0, 0};
    bool is_walkable;
    glm::vec3 color;
};

enum class CreatureState { IDLE, WANDERING, ATTACKING, CHASING };

// NPCs like bunnies, Yeti, wolves
struct Creature {
    int type;
    glm::vec2 target_position = {0, 0};

    float speed;

    float detection_radius;
    float attack_radius = 1.0f;
    float wander_cooldown = 0.0f;

    CreatureState state = CreatureState::IDLE;
};

// used for Entities that cause damage
struct Deadly {
    int damage;
};

// used for Entities that can die
struct Health {
    int hp;
};

// Entities that can be interacted with by the player
struct Interactable {
    std::vector<ItemType> a_requisites;

    Interactable(const std::vector<ItemType>& requisites = {}) : a_requisites(requisites) {}
};

// Entities with this component will be tracked by the proximity system
struct Proximity {
    float threshold_distance;
};

// Assigned by the proximity system when the enemy is within its threshold (defined by Proximity)
struct Nearby {};

// Stucture to store collision information
struct Collision {
    // Note, the first object is stored in the ECS container.entities
    Entity other;  // the second object involved in the collision

    Collision(Entity a_other) : other(a_other) {}
};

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
    glm::vec2 position = {0, 0};
    float angle = 0;
    glm::vec2 velocity = {0, 0};
    glm::vec2 scale = {10, 10};

    Motion(vec2 a_position = vec2(0.f), float a_angle = 0.f, vec2 a_velocity = vec2(0.f), vec2 a_scale = vec2(1.f)) :
        position(a_position),
        angle(a_angle),
        velocity(a_velocity),
        scale(a_scale) {}
};

struct AABB {
    glm::vec2 top_left = {-1.f, 1.f};
    glm::vec2 top_right = {1.f, 1.f};
    glm::vec2 bottom_left = {-1.f, -1.f};
    glm::vec2 bottom_right = {1.f, -1.f};
};

// Tween component which all stores keyframes
// The first keyframe defines the initial state
struct Tween {
    bool destroy_on_complete;
    float timer;
    int index;
    Keyframe curr_state;
    std::vector<Keyframe> keyframes;

    Tween(bool a_destroy_on_complete = true, const std::vector<Keyframe>& a_keyframes = {Keyframe()}) :
        destroy_on_complete(a_destroy_on_complete),
        timer(0.f),
        index(1),
        curr_state(a_keyframes[0]),
        keyframes(a_keyframes) {};
};

struct Sprite {
    LayerType layer;
    int channel;       // different animation track
    int max_channels;  // maximum different animation tracks
    int frame;         // frame in the animation
    int max_frame;     // maximum frame for that channel of animation
    glm::vec2 anchor;  // where the texture is anchored to the position of the entity
    Texture texture;
};

enum class TileType { WATER, GRASS, SAND, SNOW, JUNGLE, DIRT, WOOD };
enum class CreatureTypes { BUNNIES, YETI, WOLFS, BAT, SLIME, BUTTERFLY };

const std::vector<Tile> tile_list = {{(int)TileType::WATER, false, {0, 183, 239}},
                                     {(int)TileType::GRASS, true, {34, 177, 76}},
                                     {(int)TileType::SAND, true, {0xff, 0xf2, 0x9c}}};
