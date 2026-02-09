#include "systems/physics_final_draw.hpp"
#include "core/ecs/registry.hpp"

void PhysSystemDraw::initialize(int a_priority) {
    GameSystem::initialize(a_priority);
}

void PhysSystemDraw::step(float dt) {
    for (Entity& e : registry.world_objects.entities) {
        WorldObject& wm = registry.world_objects.get(e);
        Motion& m = registry.motions.get(e);

        m.position = wm.position;
    }
}
