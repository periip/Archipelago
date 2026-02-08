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

class CollisionResolveSystem : public GameSystem<CollisionResolveSystem> {
    int priority;

    float tiebreaker_threshold;

    public:

    void initialize(int a_priority, float tiebreak);

    void step(float dt) override;

    private:

    // we want to resolve collision by closest 
    std::vector<CollisionDepth> get_sorted_depths();
    
    // get the corner closest to origin of other
    vec2 deepest_corner(BoundingBox& b, BoundingBox& b_other, WorldObject& wm, WorldObject& wm_other);

    // displaces two overlapping entities
    void new_displaced(Entity& e, Entity& o);

    std::vector<vec2> get_corners(BoundingBox& b);
    std::vector<vec2> get_opposite_corners(BoundingBox& b);

    int index_of_closest_corner(std::vector<vec2> corners, WorldObject& wm);

    int index_of_closest_corner_tiebreak(std::vector<vec2> corners,
                                         WorldObject& wm, vec2 tiebreak_corner);

    vec2 get_intersection_point(vec2 close_corner, vec2 close_corner_other,
                                vec2 far_corner);
};
