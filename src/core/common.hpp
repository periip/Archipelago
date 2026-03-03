#pragma once

// stlib
#include <functional>
#include <optional>

// glfw (OpenGL)
#ifndef NOMINMAX
#define NOMINMAX
#endif

#define GLM_ENABLE_EXPERIMENTAL

// The glm library provides vector and matrix operations as in GLSL
#include <core/config.hpp>
#include <glm/gtx/norm.hpp>  // length2
#include <glm/gtx/string_cast.hpp>
#include <glm/matrix.hpp>  // ivec2
#include <project_path.hpp>

using namespace glm;

template <class T>
using reference_optional = std::optional<std::reference_wrapper<T>>;

// Simple utility functions to avoid mistyping directory name
// audio_path("audio.ogg") -> data/audio/audio.ogg
// Get defintion of PROJECT_SOURCE_DIR from:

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
