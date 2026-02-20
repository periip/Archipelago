#pragma once

#include <nlohmann/json.hpp>

#include "core/common.hpp"
#include "json/glm.hpp"

using json = nlohmann::json;

struct SpriteVertex {
    vec3 position;  // 3D position in world
    vec2 tex_coord;
};

struct ScreenVertex {
    vec2 position;  // 2D screen position
};

struct CharacterVertex {
    vec2 position;  // 2D screen position
    vec2 tex_coord;
};
