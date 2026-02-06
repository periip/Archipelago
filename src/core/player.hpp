#pragma once

#include <glm/mat4x4.hpp>

#include "core/ecs/components.hpp"
#include "ecs/entity.hpp"
#include "logger.hpp"

using glm::mat4;

class GlobalPlayer {
    static Logger logger;
    Entity _entity;
    Motion _motion;
    float _hfov;

public:
    Entity entity();
    Motion& motion();
    mat4 get_view_matrix();
    mat4 get_projection_matrix(float aspect_ratio);

    void initialize();
    ~GlobalPlayer();

    static constexpr float MAX_VELOCITY = 59.f;
    static constexpr vec2 WORLD_SPAWN = {512.f, 350.f};
};

extern GlobalPlayer g_player;
