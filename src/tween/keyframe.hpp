#pragma once

#include <glm/vec2.hpp>
#include <glm/vec3.hpp>
#include <glm/vec4.hpp>

#include "core/format.hpp"
#include "easing_functions.hpp"

using namespace glm;

// Keyframe struct which stores how basic attributes should be interpolated to
struct Keyframe {
    float time;
    // Change in position (not actual location)
    vec3 position;
    // Change in scale (vec2(1.f) is the base)
    vec2 scale;
    // Change in rotation
    vec3 rotation;
    // EXACT color transition (not offset)
    vec4 color;
    // Blending function
    EasingFunction* func;

    Keyframe(float a_time = 0.f, vec3 a_position = vec3(0.f), vec2 a_scale = vec2(1.f), vec3 a_rotation = vec3(0.f),
             vec4 a_color = vec4(1.f, 1.f, 1.f, 1.f), EasingFunction* a_func = &EasingFunctions::linear) :
        time(a_time),
        position(a_position),
        scale(a_scale),
        rotation(a_rotation),
        color(a_color),
        func(a_func) {}

    operator std::string() const {
        return format(
            "[Keyframe[time=%.f, position=(%f, %f, %f), scale=(%f, %f), "
            "rotation=%f, color=(%f, %f, %f, %f)]]",
            time, position.x, position.y, position.z, scale.x, scale.y, rotation.z, color.r, color.g, color.b, color.a);
    }
};
