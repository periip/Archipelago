#pragma once

#include <cassert>
#include <iostream>
#include <typeinfo>
#include <math.h>

#include "core/common.hpp"
#include "core/ecs/registry.hpp"
#include "core/logger.hpp"
#include "core/player.hpp"

inline int WANDER_MIN = -1;
inline int WANDER_MAX = 1;
inline float WANDER_COOLDOWN = 100.0f;

// how close to be to a passive creasure for it to wander
inline float WANDER_DIST = 200.0f;

class Creature_Systems {
public:
    static Logger logger;

    // Determines a creatures next action
    void creatures_ai_system();

    // moves the creature based on its state
    void creatures_movement_system(float elapsed_ms);

    // handles hostiles attacks
    void ceatures_attack_system(float elapsed_ms);
};
