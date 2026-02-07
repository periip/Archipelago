#pragma once

#include "core/ecs/components.hpp"
#include "ecs/entity.hpp"
#include "logger.hpp"

class GlobalPlayer {
    static Logger logger;
    Entity _entity;
    Motion _motion;

public:
    Entity entity();
    Motion& motion();
    Inventory& inventory();

    void initialize();
    ~GlobalPlayer();

    static constexpr float MAX_VELOCITY = 59.f;
    static constexpr vec2 WORLD_SPAWN = {512.f, 350.f};
    static constexpr size_t INVENTORY_SIZE = 10;
};

extern GlobalPlayer g_player;
