#pragma once
#include "core/ecs/components.hpp"
#include <glm/vec2.hpp>

struct Creature;
struct Transform;
struct Motion;

struct AIContext {
    Creature& creature;
    const Transform& transform;
    Motion& motion;
    const glm::vec2& player_pos;
    float elapsed_ms;
};

using AIUpdate = void (*)(AIContext&);