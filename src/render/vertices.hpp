#pragma once

#include <nlohmann/json.hpp>

#include "core/common.hpp"
#include "json/glm.hpp"

using json = nlohmann::json;

struct SpriteVertex {
    vec3 position;
    vec2 tex_coord;
};

struct ScreenVertex {
    vec2 position;
};
