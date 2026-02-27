#include <memory>
#include "systems/creatures/creature_ai.hpp"

class ChaseAttackDecorator : public CreatureAI {
    std::unique_ptr<CreatureAI> inner_ai;
    float detection_radius;
    float attack_radius;

public:
    ChaseAttackDecorator(std::unique_ptr<CreatureAI> inner_ai, 
                          float detection_radius, 
                          float attack_radius);
    void update(AIContext& ctx) override;
};