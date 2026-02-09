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
    vec4 deepest_corner(BoundingBox& b, BoundingBox& b_other, WorldObject& wm, WorldObject& wm_other);

    // displaces two overlapping entities
    void new_displaced(Entity& e, Entity& o);

    std::vector<vec2> get_corners(BoundingBox& b);
    std::vector<vec2> get_opposite_corners(BoundingBox& b);

    int index_of_closest_corner(std::vector<vec2> corners, WorldObject& wm);

    int index_of_closest_corner_tiebreak(std::vector<vec2> corners,
                                         WorldObject& wm, vec2 tiebreak_corner);

    vec4 get_intersection_point(vec2 close_corner, vec2 close_corner_other,
                                vec2 far_corner);

    // return vector is distance vector if both objects can't move
    // or just the angle of incoming motion if this object has motion
    // DESIGN ISSUE objects get moved like neither have motion if the 'head' of the pair doesn't have a motion
    // this returns a normalized vector as we only need its direction
    vec2 get_angle_of_return(Entity& e, WorldObject& wm_e, WorldObject& wm_o);

    // moves and updates boxes of objects displaced
    void displace_objects(WorldObject& wm_e, WorldObject& wm_o,
                          BoundingBox& b_e, BoundingBox& b_o, vec2 displace_vector);

    // updates velocities of objects
    void update_velocities(Entity& e, Entity& o, WorldObject& wm_e, WorldObject& wm_o);
};
