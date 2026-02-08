#include "core/ecs/components.hpp"
#include "core/logger.hpp"
#include "systems/game_system.hpp"

struct CollisionDepth {
    float depth;
    Entity& ent;

    bool operator<(const CollisionDepth& other) const {
        return (depth < other.depth);
    }
};

struct AABBCorner {
    vec2 pos;
    vec2 furthest_corner;
};

class CollisionResolveSystem : public GameSystem<CollisionResolveSystem> {
    int priority;

    public:

    void initialize(int a_priority);

    void step(float dt) override;

    private:

    // we want to resolve collision by closest 
    std::vector<CollisionDepth> get_sorted_depths();
    
    // get the corner closest to origin of other
    vec2 deepest_corner(BoundingBox& b, BoundingBox& b_other, WorldObject& wm, WorldObject& wm_other);

    // displaces two overlapping entities
    void new_displaced(Entity& e, Entity& o);
};
