#pragma once

#include "glad.hpp"

// stlib
#include <fstream>  // stdout, stderr..
#include <string>
#include <tuple>
#include <vector>

// glfw (OpenGL)
#ifndef NOMINMAX
#define NOMINMAX
#endif

// The glm library provides vector and matrix operations as in GLSL
#include <entt/entity/registry.hpp>
#include <glm/ext/vector_int2.hpp>  // ivec2
#include <glm/mat3x3.hpp>           // mat3
#include <glm/vec2.hpp>             // vec2
#include <glm/vec3.hpp>             // vec3

#include "config.hpp"
#include "format.hpp"
#include "image.hpp"
#include "logger.hpp"
#include "utilities.hpp"
using namespace glm;

// Simple utility functions to avoid mistyping directory name
// audio_path("audio.ogg") -> data/audio/audio.ogg
// Get defintion of PROJECT_SOURCE_DIR from:
#include "../ext/project_path.hpp"

inline std::string config_path(const std::string& name) {
    return std::string(PROJECT_SOURCE_DIR) + "configs/" + name;
};

inline std::string shader_path(const std::string& name) {
    return std::string(PROJECT_SOURCE_DIR) + "shaders/" + name;
}

inline std::string texture_path(const std::string& name) {
    return std::string(PROJECT_SOURCE_DIR) + "assets/textures/" + name;
}

#ifndef M_PI
#define M_PI 3.14159265358979323846f
#endif

inline int WANDER_MIN = -1;
inline int WANDER_MAX = 1;
inline float WANDER_COOLDOWN = 100.0f;

// how close to be to a passive creasure for it to wander
inline float WANDER_DIST = 200.0f;

bool gl_has_errors();
