#pragma once

#include "systems/creatures/creature_ai_base.hpp"

struct CreatureAIParams;

class HostileAI : public CreatureAI {
protected:
    void chase_and_attack(AIContext& ctx, const CreatureAIParams& p);
};

class SlimeAI : public HostileAI {
public:
    void update(AIContext& ctx) override;
};

class SkeletonAI : public HostileAI {
public:
    void update(AIContext& ctx) override;
};