#include "keyframes.hpp"

namespace TweenKeyframes {
const std::vector<Keyframe>& float_and_fade(const float time, const vec2& end_pos) {
    static const std::vector<Keyframe> keyframes = {
        Keyframe(),
        Keyframe(time, end_pos, 0.f, vec2(1.f), vec4(vec3(1.f), 0.f)),
    };
    return keyframes;
}

const std::vector<Keyframe>& rotate_and_fade() {
    static const std::vector<Keyframe> keyframes = {
        Keyframe(),
        Keyframe(2000.f, vec2(-60.f, -20.f), 90.f, vec2(1.f), vec4(1.f), &EasingFunctions::ease_in_quad),
        Keyframe(2000.f, vec2(-60.f, -20.f), 90.f, vec2(1.f), vec4(vec3(1.f), 0.f)),
    };
    return keyframes;
}

const std::vector<Keyframe>& fade_out(const float time) {
    static const std::vector<Keyframe> keyframes = {
        Keyframe(),
        Keyframe(time, vec2(0.f), 0.f, vec2(1.f), vec4(vec3(1.f), 0.f), &EasingFunctions::ease_in_quad),
    };
    return keyframes;
}

const std::vector<Keyframe>& slow_pulse(const float time, const float scale, const float darken) {
    static const std::vector<Keyframe> keyframes = {
        Keyframe(),
        Keyframe(time, vec2(0.f), 0.f, vec2(scale), vec4(darken), &EasingFunctions::ease_out_quad),
        Keyframe(time, vec2(0.f), 0.f, vec2(1.f), vec4(1.f), &EasingFunctions::ease_in_quad),
    };
    return keyframes;
}

const std::vector<Keyframe>& colour_flash(const float time, const vec4& colour) {
    static const std::vector<Keyframe> keyframes = {
        Keyframe(), Keyframe(0.f, vec2(0.f), 0.f, vec2(1.f), vec4(colour)),
        Keyframe(time, vec2(0.f), 0.f, vec2(1.f), vec4(1.f), &EasingFunctions::ease_out_quad)};
    return keyframes;
}
};  // namespace TweenKeyframes
