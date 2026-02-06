#pragma once

#include <cassert>
#include <typeinfo>
#include <iostream>

#include "core/ecs/registry.hpp"
#include "core/player.hpp"
#include "core/ecs/registry.hpp"
#include "core/common.hpp"
#include "core/logger.hpp"

class Creature_Systems {
public:
    // Determines a creatures next action
    void creatures_ai_system();

    // moves the creature based on its state
    void creatures_movement_system(float elapsed_ms);
    
    // handles hostiles attacks
    void ceatures_attack_system(float elapsed_ms);

    static Logger logger;
    

};
