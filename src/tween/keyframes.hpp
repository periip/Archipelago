#pragma once

#include <vector>

#include "core/ecs/components.hpp"

namespace TweenKeyframes {
const std::vector<Keyframe> float_and_fade(float time, const vec2& end_pos);
const std::vector<Keyframe> bounce(float time, const vec2& end_pos);
const std::vector<Keyframe> tree_fall_and_fade(vec2 rotation_anchor);
const std::vector<Keyframe> fade_out(float time);
const std::vector<Keyframe> shrink_to_zero(float time);
const std::vector<Keyframe> slow_pulse(float time, float scale, float darken);
const std::vector<Keyframe> colour_flash(float time, const vec4& colour);
const std::vector<Keyframe> colour_pulse(const float time, const vec4& dim_colour, const vec4& bright_colour);
const std::vector<Keyframe> death_fade(float time);
const std::vector<Keyframe> float_pos(float time, const vec2& end_pos);
};  // namespace TweenKeyframes
