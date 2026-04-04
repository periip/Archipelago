#pragma once

// glfw (OpenGL)
#ifndef NOMINMAX
#define NOMINMAX
#endif

using namespace glm;

#ifndef M_PI
#define M_PI 3.14159265358979323846f
#endif

const float NOTIFICATION_OPAQUE_DURATION = 2000;
const float NOTIFICATION_FADE_DURATION = 1000;
const int TILE_SIZE = 16;
const int WINDOW_WIDTH = 2880;
const int WINDOW_HEIGHT = 2240;
const int HITBOX_WIDTH = 8;
const int HITBOX_HEIGHT = 8;

namespace glm {
inline bool operator<(const i16vec2& lhs, const i16vec2& rhs) noexcept {
    if (lhs.x == rhs.x) {
        return lhs.y < rhs.y;
    }
    return lhs.x < rhs.x;
}

inline bool operator>=(const i16vec2& lhs, const i16vec2& rhs) noexcept {
    return !(lhs < rhs);
}

inline bool operator>(const i16vec2& lhs, const i16vec2& rhs) noexcept {
    return rhs < lhs;
}

inline bool operator<=(const i16vec2& lhs, const i16vec2& rhs) noexcept {
    return !(lhs > rhs);
}
};  // namespace glm
