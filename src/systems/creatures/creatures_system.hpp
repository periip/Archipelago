#pragma once

#include "core/common.hpp"
#include "core/ecs/creature_definitions.hpp"
#include "core/ecs/registry.hpp"
#include "core/logger.hpp"
#include "core/map.hpp"
#include "core/player.hpp"
#include "core/randomizer.hpp"
#include "render/sprite_handler.hpp"
#include "systems/player_control_system.hpp"
#include "systems/render_system.hpp"

#include "core/map.hpp"
#include "core/randomizer.hpp"
#include "systems/creatures/creatures_system.hpp"

inline float WANDER_COOLDOWN = 1000.0f;
inline float WANDER_DIST = 1000.0f;
inline float SPAWN_COOLDOWN = 1000.f;
inline float MIN_MOVEMENT = 150.0f;
inline float SAFE_SCREEN_WIDTH = 900.f;
inline float SAFE_SCREEN_HEIGHT = 600.f;

class CreatureSystem {
public:
    static CreatureSystem* get_instance() {
        static CreatureSystem instance;
        return &instance;
    }

    void initialize();
    void step(float elapsed_ms);

    void spawn_creature_of_type(CreatureType type);

    float remove_small_magnitudes(float num, float min_val);
    vec2 pick_wander_target(const vec2& origin);

private:
    CreatureSystem() = default;

    static Logger logger;
    float spawn_countdown = SPAWN_COOLDOWN;

    void ai_system(float elapsed_ms);
    void movement_system(float elapsed_ms);
    void attack_system();
    void spawn_system(float elapsed_ms);
};
