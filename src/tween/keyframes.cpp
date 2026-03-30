#include "keyframes.hpp"

#include "easing_functions.hpp"

namespace TweenKeyframes {
// TODO(Leave)(peyton) template these to avoid lots of copies in memory
const std::vector<Keyframe> float_and_fade(const float time, const vec2& end_pos) {
    return {
        Keyframe(),
        Keyframe(time, end_pos, 0.f, vec2(1.f), vec4(vec3(1.f), 0.f)),
    };
}

const std::vector<Keyframe> bounce(const float time, const vec2& end_pos) {
    return {
        Keyframe(),
        Keyframe(time, end_pos, 0.f, vec2(1.f), vec4(1.f)),
        Keyframe(time, vec2(0.f), 0.f, vec2(1.f), vec4(1.f)),
    };
}

const std::vector<Keyframe> tree_fall_and_fade(vec2 rotation_anchor) {
    return {
        Keyframe(),
        Keyframe(2000.f, vec2(0.f), 90.f, vec2(1.f), vec4(1.f), EasingType::EASE_IN_QUAD, rotation_anchor),
        Keyframe(2000.f, vec2(0.f), 90.f, vec2(1.f), vec4(vec3(1.f), 0.f), EasingType::LINEAR, rotation_anchor),
    };
}

const std::vector<Keyframe> fade_out(const float time) {
    return {
        Keyframe(),
        Keyframe(time, vec2(0.f), 0.f, vec2(1.f), vec4(vec3(1.f), 0.f), EasingType::EASE_IN_QUAD),
    };
}

const std::vector<Keyframe> shrink_to_zero(const float time) {
    return {
        Keyframe(),
        Keyframe(time, vec2(0.f), 0.f, vec2(0.f), vec4(1.f), EasingType::EASE_IN_QUAD),
    };
}

const std::vector<Keyframe> slow_pulse(const float time, const float scale, const float darken) {
    return {
        Keyframe(),
        Keyframe(time, vec2(0.f), 0.f, vec2(scale), vec4(darken), EasingType::EASE_OUT_QUAD),
        Keyframe(time, vec2(0.f), 0.f, vec2(1.f), vec4(1.f), EasingType::EASE_IN_QUAD),
    };
}

const std::vector<Keyframe> colour_flash(const float time, const vec4& colour) {
    return {Keyframe(), Keyframe(0.f, vec2(0.f), 0.f, vec2(1.f), vec4(colour)),
            Keyframe(time, vec2(0.f), 0.f, vec2(1.f), vec4(1.f), EasingType::EASE_OUT_QUAD)};
}

const std::vector<Keyframe> colour_pulse(const float time, const vec4& dim_colour, const vec4& bright_colour) {
    return {Keyframe(), Keyframe(0.f, vec2(0.f), 0.f, vec2(1.f), vec4(dim_colour)),
            Keyframe(time, vec2(0.f), 0.f, vec2(1.f), vec4(bright_colour), EasingType::EASE_OUT_QUAD),
            Keyframe(time, vec2(0.f), 0.f, vec2(1.f), vec4(dim_colour), EasingType::EASE_IN_QUAD)};
}

const std::vector<Keyframe> death_fade(const float time) {
    return {Keyframe(), Keyframe(time, vec2(0.f), 0.f, vec2(1.f), vec4(vec3(1.f, 0.f, 0.f), 0.f), EasingType::LINEAR)};
}

const std::vector<Keyframe> float_pos(const float time, const vec2& end_pos) {
    return {Keyframe(), Keyframe(time, end_pos, 0.f, vec2(1.f), vec4(1.f), EasingType::EASE_OUT_QUAD)};
}
};  // namespace TweenKeyframes
