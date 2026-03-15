#pragma once

#include <glm/ext/vector_int2.hpp>

#include "core/ecs/entity.hpp"
#include "core/ecs/registry.hpp"
#include "game_system.hpp"
#include "GLFW/glfw3.h"

static std::unordered_map<int, vec2> DIR_TO_VEC = {
    {0, vec2(0.f, 1.f)}, {1, vec2(1.f, 0.f)}, {2, vec2(0.f, -1.f)}, {3, vec2(-1.f, 0.f)}};

class TideSystem : public GameSystem<TideSystem> {
    friend class Singleton<TideSystem>;

    std::unordered_map<int, std::vector<TideTile>> water_levels;

    int current_tide_level;

public:
    void initialize(int a_priority) override;

    void step(float dt) override;

    void register_tide_tile(glm::vec2 tile_loc, int water_depth, int directionality);

    void place_tide_tile(const TideTile& tty);

    void remove_tide_tile(const TideTile& tt);

    //// we assume that
    //// - tides of a higher level are always 'further in' than that of a lower level
    //// - tides only move in orthogonal directions
    //// - tides don't overlap
    // Entity tide_at(glm::ivec2 tile_coord);

    std::string get_system_name() override;
};
