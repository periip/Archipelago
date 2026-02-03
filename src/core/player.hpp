#pragma once

#include "core/ecs/components.hpp"
#include "ecs/entity.hpp"
#include "logger.hpp"
#include "singleton.hpp"

class GlobalPlayer {
    static Logger logger;
    Entity _entity;
    Motion _motion;

public:
    Entity entity();
    Motion& motion();

    void initialize();
    ~GlobalPlayer();

    static constexpr float MAX_VELOCITY = 10.f;
};

extern GlobalPlayer g_player;
