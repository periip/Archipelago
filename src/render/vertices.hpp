#pragma once
#include <glm/vec2.hpp>
#include <glm/vec3.hpp>

using glm::ivec2;
using glm::mat4;
using glm::vec2;
using glm::vec3;
using glm::vec4;

struct SpriteVertex {
    vec3 position;  // 3D position in world
    vec2 tex_coord;
};

struct ScreenVertex {
    vec2 position;  // 2D screen position
};

struct TextVertex {
    vec2 position;
    vec2 tex_coord;
};

struct InstanceData {
    mat4 model_matrix;
    vec4 color;
    ivec2 subspace_position;
};
