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

#define GLM_ENABLE_EXPERIMENTAL

// The glm library provides vector and matrix operations as in GLSL
#include <entt/entity/registry.hpp>
#include <glm/ext/vector_int2.hpp>  // ivec2
#include <glm/gtx/string_cast.hpp>
#include <glm/mat3x3.hpp>  // mat3
#include <glm/vec2.hpp>    // vec2
#include <glm/vec3.hpp>    // vec3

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

inline std::string config_path(const std::string &name) {
    return std::string(PROJECT_SOURCE_DIR) + "configs/" + name;
};

inline std::string shader_path(const std::string &name) {
    return std::string(PROJECT_SOURCE_DIR) + "shaders/" + name;
}

inline std::string texture_path(const std::string &name) {
    return std::string(PROJECT_SOURCE_DIR) + "assets/textures/" + name;
} 

// peyton wrote
template <class T, class Alloc, class U>
constexpr bool contains(const std::vector<T, Alloc>& v, const U& value) {
    return std::find(v.begin(), v.end(), value) != v.end();
}

#ifndef M_PI
#define M_PI 3.14159265358979323846f
#endif

struct Math {
    static constexpr float edist2(const vec2 &a, const vec2 &b) {
        return (b.x - a.x) * (b.x - a.x) + (b.y - a.y) * (b.y - a.y);
    }
};

bool gl_has_errors();
