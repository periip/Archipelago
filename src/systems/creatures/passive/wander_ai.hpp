#include "systems/creatures/creature_ai.hpp"

class WanderAI : public CreatureAI {
public:
    WanderAI(float wander_cooldown_ms = WANDER_COOLDOWN, float wander_radius = 150.f);
    void update(AIContext& ctx) override;
};
