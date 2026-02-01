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
using namespace glm;

// Simple utility functions to avoid mistyping directory name
// audio_path("audio.ogg") -> data/audio/audio.ogg
// Get defintion of PROJECT_SOURCE_DIR from:
#include "../ext/project_path.hpp"

inline std::string config_path(const std::string& name) {
    return std::string(PROJECT_SOURCE_DIR) + "/configs/" + name;
};

inline std::string shader_path(const std::string& name) {
    return std::string(PROJECT_SOURCE_DIR) + "/shaders/" + name;
}

inline std::string texture_path(const std::string& name) {
    return std::string(PROJECT_SOURCE_DIR) + "/assets/textures/" + name;
}

#ifndef M_PI
#define M_PI 3.14159265358979323846f
#endif

// The 'Transform' component handles transformations passed to the Vertex shader
// (similar to the gl Immediate mode equivalent, e.g., glTranslate()...)
// We recommend making all components non-copyable by derving from
// ComponentNonCopyable
struct Transform {
    mat3 mat = {{1.f, 0.f, 0.f},
                {0.f, 1.f, 0.f},
                {0.f, 0.f, 1.f}};  // start with the identity
    void scale(vec2 scale);
    void rotate(float radians);
    void translate(vec2 offset);
};

bool gl_has_errors();
