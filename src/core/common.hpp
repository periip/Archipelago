#pragma once

// stlib
#include <functional>
#include <optional>

// glfw (OpenGL)
#ifndef NOMINMAX
#define NOMINMAX
#endif

// The glm/glm.hpp library is precompiled.
#include <glm/glm.hpp>

using namespace glm;

template <class T>
using reference_optional = std::optional<std::reference_wrapper<T>>;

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
