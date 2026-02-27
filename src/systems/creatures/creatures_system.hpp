#pragma once

#include <cassert>
#include <iostream>
#include <math.h>
#include <typeinfo>

#include "core/common.hpp"
#include "core/ecs/registry.hpp"
#include "core/logger.hpp"
#include "core/map.hpp"
#include "core/player.hpp"
#include "core/randomizer.hpp"
#include "systems/player_control_system.hpp"
#include "systems/render_system.hpp"

inline int WANDER_MIN = -1;
inline int WANDER_MAX = 1;
inline float WANDER_COOLDOWN = 1000.0f;

// how close to be to a passive creasure for it to wander
inline float WANDER_DIST = 1000.0f;

inline float SPAWN_COOLDOWN = 1000.f;
inline float spawn_countdown = 1000.f;

// not have barely visable movements
inline float MIN_MOVEMENT = 150.0f;
inline float YEET_VALUE = 50.0f;

// Screen bounds as percentages of the current render size.
inline float SAFE_SCREEN_WIDTH_PERCENT = 1.0f;
inline float SAFE_SCREEN_HEIGHT_PERCENT = 1.0f;

class Creature_Systems {
public:
    static Logger logger;

    // Determines a creatures next action
    void creatures_ai_system();

    // moves the creature based on its state
    void creatures_movement_system(float elapsed_ms);

    // handles hostiles attacks
    void creatures_attack_system(float elapsed_ms);

    // spawn in a creature
    void spawn_creatures(float elapsed_ms);

    // prevent small steps
    float remove_small_magnitues(float num, float min_val);
};
