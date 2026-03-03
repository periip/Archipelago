#pragma once
#include "core/common.hpp"

struct SpriteVertex {
    vec3 position;  // 3D position in world
    vec2 tex_coord;
};

struct ScreenVertex {
    vec2 position;  // 2D screen position
};
