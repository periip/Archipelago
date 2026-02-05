#pragma once

#include "systems/game_system.hpp"
#include "core/logger.hpp"
#include "core/ecs/components.hpp"

/**
 * System responsible for checking tiles player is currently on.
 */
class TileSystem : public GameSystem<TileSystem> {
    friend class Singleton<TileSystem>;
    float timer;
    bool is_colliding;

public:
    void initialize(int a_priority) override;

    void step(float dt) override;

    Tile find_tile_by_color(vec3 color);

    bool get_is_colliding();
    bool is_tile_walkable(vec2 pos);
};
