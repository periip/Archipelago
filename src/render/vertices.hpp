#pragma once
#include <glm/vec2.hpp>

using glm::vec2;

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
