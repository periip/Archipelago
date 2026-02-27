#pragma once

#include "core/ecs/components.hpp"
#include "systems/creatures/creature_ai.hpp"

class PassiveAI : public CreatureAI {
public:
    using CreatureAI::CreatureAI;
    void update(AIContext& ctx) override;
};
