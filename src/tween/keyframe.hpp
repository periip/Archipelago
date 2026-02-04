#pragma once

#include <functional>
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
    std::function<float(float)>* func;

    Keyframe(float time = 0.f, vec3 position = vec3(0.f),
             vec2 scale = vec2(1.f), vec3 rotation = vec3(0.f),
             vec4 color = vec4(1.f, 1.f, 1.f, 1.f),
             std::function<float(float)>* func = &EasingFunctions::linear)
        : time(time),
          position(position),
          scale(scale),
          rotation(rotation),
          color(color),
          func(func) {}

    operator std::string() const {
        return format(
            "[Keyframe[time=%.f, position=(%f, %f, %f), scale=(%f, %f), "
            "rotation=%f, color=(%f, %f, %f, %f)]]",
            time, position.x, position.y, position.z, scale.x, scale.y,
            rotation.z, color.r, color.g, color.b, color.a);
    }
};
