#include "keyframes.hpp"

namespace TweenKeyframes {
const std::vector<Keyframe>& float_up_and_fade() {
    static const std::vector<Keyframe> keyframes = {
        Keyframe(),
        Keyframe(2000.f, vec2(0.f, 10.f), 0.f, vec2(1.f), vec4(vec3(1.f), 0.f)),
    };
    return keyframes;
}

const std::vector<Keyframe>& rotate_and_fade() {
    static const std::vector<Keyframe> keyframes = {
        Keyframe(),
        Keyframe(2000.f, vec2(-5.f, -2.f), 90.f, vec2(1.f), vec4(1.f), &EasingFunctions::ease_in_quad),
        Keyframe(2000.f, vec2(-5.f, -2.f), 90.f, vec2(1.f), vec4(vec3(1.f), 0.f)),
    };
    return keyframes;
}
};  // namespace TweenKeyframes
