#pragma once

#include "core/common.hpp"

struct Transform {
    vec3 position;
    vec2 scale;
    vec3 rotation;

    Transform(vec3 position = vec3(0.f), vec2 scale = vec2(1.f), vec3 rotation = vec3(0.f)) :
        position(position),
        scale(scale),
        rotation(rotation) {}
};
