#pragma once

#include "core/common.hpp"
#include "core/ecs/creature_definitions.hpp"
#include "core/ecs/registry.hpp"
#include "core/logger.hpp"
#include "core/map.hpp"
#include "core/player.hpp"
#include "core/randomizer.hpp"
#include "render/sprite_handler.hpp"
#include "systems/creatures/creatures_system.hpp"
#include "systems/player_control_system.hpp"
#include "systems/render_system.hpp"

inline float WANDER_COOLDOWN = 10000.0f;
inline float WANDER_DIST = 1000.0f;
inline float SPAWN_COOLDOWN = 5000.f;
inline float MIN_MOVEMENT = 150.0f;
inline float SAFE_SCREEN_WIDTH = 900.f;
inline float SAFE_SCREEN_HEIGHT = 600.f;

class CreatureSystem : public GameSystem<CreatureSystem> {
    friend class Singleton<CreatureSystem>;

public:
    void initialize(int a_priority) override;

    void step(float dt) override;

    std::string get_system_name() override;
    void spawn_creature_of_type(CreatureType type);

private:
    CreatureSystem() = default;

    static Logger logger;
    float spawn_countdown = SPAWN_COOLDOWN;

    // Systems
    void ai_system(float elapsed_ms);
    void attack_system();
    void spawn_system(float elapsed_ms);
};
