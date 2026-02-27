#pragma once

#include "systems/creatures/creature_ai_base.hpp"

// Mimic sits completely still until player gets close, then attacks
class MimicAI : public CreatureAI {
public:
    void update(AIContext& ctx) override;

private:
    static constexpr float TRIGGER_RADIUS = 100.f;
    static constexpr float ATTACK_RADIUS  = 30.f;
    bool triggered = false;
};