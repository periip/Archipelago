#pragma once

#include "systems/creatures/creature_ai_base.hpp"

struct CreatureAIParams;

class NeutralAI : public CreatureAI {
protected:
    bool is_aggro = false;

    void on_hit(AIContext& ctx);
    void chase_and_attack(AIContext& ctx, const CreatureAIParams& p);
    void wander_neutral(AIContext& ctx, const CreatureAIParams& p);
};

class GooseAI : public NeutralAI {
public:
    void update(AIContext& ctx) override;
};

class WolfAI : public NeutralAI {
public:
    void update(AIContext& ctx) override;
};