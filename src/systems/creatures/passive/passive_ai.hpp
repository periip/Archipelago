#include "core/ecs/components.hpp"
#include "systems/creatures/creature_ai_base.hpp"

class PassiveAI : public CreatureAI {
protected:
    // Shared helper for passive creatures  defined in passive_ai.cpp, not inline
    void flee_and_wander(AIContext& ctx, float flee_radius, float flee_distance, float wander_cooldown,
                         float wander_radius);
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
