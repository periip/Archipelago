#pragma once

#include "systems/creatures/creature_ai_base.hpp"

class NeutralAI : public CreatureAI {
protected:
    bool is_aggro = false;

    // Called externally when this creature takes damage
    void on_hit(AIContext& ctx);

    void chase_and_attack(AIContext& ctx, float attack_radius);
    void wander_neutral(AIContext& ctx, float cooldown = WANDER_COOLDOWN, float radius = 150.f);
};

class GooseAI : public NeutralAI {
public:
    void update(AIContext& ctx) override;
};

class WolfAI : public NeutralAI {
public:
    void update(AIContext& ctx) override;
};