#pragma once

#include <queue>

#include "core/common.hpp"
#include "systems/creatures/creature_constants.hpp"
#include "systems/creatures/creatures_system.hpp"
#include "systems/render_system.hpp"

class CreatureSystem final : public GameSystem<CreatureSystem> {
    friend class Singleton<CreatureSystem>;

public:
    void initialize(int a_priority) override;

    void step(float dt) override;

    std::string get_system_name() override;

    bool spawn_creature_of_type(const CreatureType& type);

    Entity spawn_creature(vec2 pos, const CreatureType& type);

    bool spawn_test(vec2 pos);

    float get_pathfind_timer();

    void add_pathfind_timer(float dt);

    void reset_pathfind_timer();

    /**
     * @brief Pre-spawn creatures that are tied to a specific area
     */
    void pre_spawn_creatures();

    // manage spawn rates and distances to player
    const float MIN_DISTANCE_FROM_PLAYER = 141.f;  // Distance of ~12 tiles
    const float MIN_DISTANCE_FROM_PLAYER_SQ = MIN_DISTANCE_FROM_PLAYER * MIN_DISTANCE_FROM_PLAYER;
    const float MAX_DISTANCE_FROM_PLAYER = 1120.f;
    const float MAX_DISTANCE_FROM_PLAYER_SQ = MAX_DISTANCE_FROM_PLAYER * MAX_DISTANCE_FROM_PLAYER;
    const float PER_TYPE_SPAWN_COOLDOWN = 5000.f;
    const int MAX_SPAWNS_PER_TICK = 2;

    // Pre-spawn draining
    struct PendingSpawn {
        vec2 position;
        CreatureType type;
    };

    std::vector<PendingSpawn> pending_pre_spawns;
    static constexpr int PRE_SPAWNS_PER_FRAME = 3;

    void reset() override;

private:
    float spawn_countdown = REPOPULATE_INTERVAL;
    float pathfind_timer;

    CreatureSystem() = default;

    // Systems
    void ai_system(float elapsed_ms);
    void animation_system();
    void attack_player_system(float elapsed_ms);
    void spawn_system(float elapsed_ms);
};
