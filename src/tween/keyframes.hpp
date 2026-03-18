#pragma once

#include <vector>

#include "core/ecs/components.hpp"
#include "glm/ext/vector_float2.hpp"

namespace TweenKeyframes {
const std::vector<Keyframe> float_and_fade(float time, const vec2& end_pos);
const std::vector<Keyframe> bounce(float time, const vec2& end_pos);
const std::vector<Keyframe> tree_fall_and_fade(vec2 rotation_anchor);
const std::vector<Keyframe> fade_out(float time);
const std::vector<Keyframe> slow_pulse(float time, float scale, float darken);
const std::vector<Keyframe> colour_flash(float time, const vec4& colour);
};  // namespace TweenKeyframes
