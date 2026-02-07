#include "core/ecs/components.hpp"
#include "core/logger.hpp"
#include "systems/game_system.hpp"

class CollisionResolveSystem : public GameSystem<CollisionResolveSystem> {
    int priority;

    public:

    void initialize(int a_priority);

    void step(float dt) override;

    private:

    // we want to resolve collision by closest 
    std::vector<float> get_sorted_depths(WorldRegion& region);
};
