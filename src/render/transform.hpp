#pragma once

#include "core/common.hpp"

struct Transform {
    vec3 position;
    vec2 scale;
    vec3 rotation;

    Transform(vec3 a_position = vec3(0.f), vec2 a_scale = vec2(1.f), vec3 a_rotation = vec3(0.f)) :
        position(a_position),
        scale(a_scale),
        rotation(a_rotation) {}
};
