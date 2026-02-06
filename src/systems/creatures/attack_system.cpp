#include "creatures_system.hpp"

void ceature_attack_system(float elapse_ms){
    for (Entity e : registry.creatures.entities) {
        
        if (!registry.deadlys.has(e)){
            continue;
        }
        
        Creature& creature = registry.creatures.get(e);
        Motion& motion = registry.motions.get(e);

        if (creature.state == Creature_State::ATTACKING){
            //decrease player health
            std::cout << "Creature is attacking" << std::endl;
        }
    }
}
