#pragma once

#include "core/ecs/components.hpp"
#include "systems/creatures/creature_ai_base.hpp"

struct CreatureAIParams;

class PassiveAI : public CreatureAI {
protected:
    void flee_and_wander(AIContext& ctx, const CreatureAIParams& p);
};

class BunnyAI : public PassiveAI {
public:
    void update(AIContext& ctx) override;
};

class ChickenAI : public PassiveAI {
public:
    void update(AIContext& ctx) override;
};

class CowAI : public PassiveAI {
public:
    void update(AIContext& ctx) override;
};
