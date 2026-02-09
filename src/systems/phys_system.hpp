#include "core/logger.hpp"
#include "core/ecs/components.hpp"
#include "systems/game_system.hpp"

class PhysSystem : public GameSystem<PhysSystem> {
    int priority;
    float interval; // cofactor on top of velocity to determine how fast something moves

    public:
    /*
        @Brief system that manages movement of objects

        also populates the regions of the world

        @param a_priority priority of system
        @param a_region_size size of each region (note each region is a square)
        @param world_size vec2 describing size limits (x & y) of world
    */
    void initialize(int a_priority, float a_region_size, vec2 world_size, float a_interval);

    /*
        @Brief updates the position of objects

        @param dt time since last step in ms
    */
    void step(float dt) override;

    // sets up a boundingbox for a game object
    void setup_box(Entity& e, WorldObject& wm);

    // made public to update boundingbox for things with no motion
    void update_region(Entity& entity, BoundingBox& b);
    
    // made public for collision resolve
    void recalculate_bbox(WorldObject& wm, BoundingBox& b);

    private:

    // float region_size; unused for now

        /*
        * @Brief moves entity by velocities
        */
        void move(WorldObject& wm, Movement& m, float dt, Entity e);

        void make_regions(float region_size, vec2 world_size);

};
