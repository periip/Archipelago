#pragma once

#include <glm/mat4x4.hpp>

#include "core/ecs/components.hpp"
#include "ecs/entity.hpp"
#include "logger.hpp"

using glm::mat4;

class GlobalPlayer {
    static Logger logger;
    Entity _entity;
    // Limits the view of the player, the higher the larger the view and vice
    // versa
    float _hfov;

public:
    Entity entity();
    Motion& motion() const;
    mat4 get_view_matrix();
    mat4 get_projection_matrix(float aspect_ratio);

    void initialize();

    static constexpr float MAX_VELOCITY = 10.f;
    static constexpr vec2 WORLD_SPAWN = {512.f, 350.f};
};

extern GlobalPlayer g_player;
