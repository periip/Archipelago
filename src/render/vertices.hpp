#pragma once
#include <glm/vec2.hpp>

using glm::ivec2;
using glm::mat3;
using glm::vec2;
using glm::vec4;

struct SpriteVertex {
    vec2 position;
    vec2 tex_coord;
};

struct ScreenVertex {
    vec2 position;  // 2D screen position
};

struct TextVertex {
    vec2 position;
    vec2 tex_coord;
};

struct TileVertex {
    vec2 position;
};

// For instanced sprites
struct InstanceData {
    mat3 model_matrix;
    vec4 color;
    ivec2 subspace_position;
    vec2 world_size;
    vec2 anchor;
    ivec2 image_size;
    ivec2 texture_size;
    float bottom_y;
};

// For instanced map tiles
struct TileInstanceData {
    vec2 tileOffset;  // dst_pos
    vec2 tileSize;    // size
    vec2 srcOffset;   // src_pos
    int hFlip;
    int vFlip;
    int diagFlip;
};
