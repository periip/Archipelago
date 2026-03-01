#pragma once
#include "systems/creatures/creature_ai.hpp"

class MimicAI : public CreatureAI {
public:
    void update(AIContext& ctx) override;

private:
    static constexpr float TRIGGER_RADIUS = 8.f;
    static constexpr float ATTACK_RADIUS = 3.f;
};
