#pragma once

#include "core/common.hpp"
#include "systems/creatures/creature_constants.hpp"
#include "systems/creatures/creatures_system.hpp"
#include "systems/render_system.hpp"
#include <queue>

class CreatureSystem final : public GameSystem<CreatureSystem> {
    friend class Singleton<CreatureSystem>;

public:
    void initialize(int a_priority) override;

    void step(float dt) override;

    std::string get_system_name() override;
    void spawn_creature_of_type(CreatureType type);

private:
    float spawn_countdown = REPOPULATE_INTERVAL;
    float single_spawn_timer = 0.f;
    std::queue<CreatureType> spawn_queue;

    CreatureSystem() = default;

    // Systems
    void ai_system(float elapsed_ms);
    void animation_system();
    void attack_player_system(float elapsed_ms);
    void spawn_system(float elapsed_ms);

    int count_live(CreatureType type) const;  // counts directly from registry
    void build_spawn_queue();
};
