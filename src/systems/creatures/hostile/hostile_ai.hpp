#include "systems/creatures/creature_ai_base.hpp"

class HostileAI : public CreatureAI {
protected:
    // Shared hostile logic: chase when in range, attack when close
    void chase_and_attack(AIContext& ctx, float attack_radius);
};

class SlimeAI : public HostileAI {
public:
    void update(AIContext& ctx) override;
};

class SkeletonAI : public HostileAI {
public:
    void update(AIContext& ctx) override;
};