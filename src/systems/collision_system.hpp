#include "core/ecs/components.hpp"
#include "core/logger.hpp"
#include "systems/game_system.hpp"

#ifndef COLLISION_AABB_
#define COLLISION_AABB_
bool collision_AABB(float box_a[], float box_b[]);
#endif

#ifndef COLLISION_BOXBOX_
#define COLLISION_BOXBOX_
bool collision_BoxBox(BoundingBox& b, BoundingBox& b_other);
#endif

#ifndef COLLISION_BOXREGION_
#define COLLISION_BOXREGION_
bool collision_BoxRegion(BoundingBox& b, WorldRegion& w);
#endif

class CollisionSystem : public GameSystem<CollisionSystem> {
    int priority;

public:
    /*
        @Brief system that detects the collision of objects
    */
    void initialize(int a_priority);

    /*
        @Brief scans objects for collision detection

        @param dt unused
    */
    void step(float dt) override;

    private: 

        void region_collisions(WorldRegion& region);

        bool get_can_collide(Entity& a, Entity& b);

        float get_depth(WorldObject& wm_1, WorldObject& wm_2);

        void verify_contained(WorldRegion& region);

        /*bool get_can_collide_mutual(Entity& a, Entity& b);*/
};
