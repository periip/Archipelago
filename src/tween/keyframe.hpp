#pragma once

#include <functional>

#include "core/common.hpp"
#include "easing_functions.hpp"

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
    const std::function<float(float)>& func;

    Keyframe(float time = 0.f, vec3 position = vec3(0.f),
             vec2 scale = vec2(1.f), vec3 rotation = vec3(0.f),
             vec4 color = vec4(1.f),
             const std::function<float(float)>& func = EasingFunctions::linear)
        : time(time),
          position(position),
          scale(scale),
          rotation(rotation),
          color(color),
          func(func) {}
};
