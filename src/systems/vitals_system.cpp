#include "vitals_system.hpp"

#include "core/ecs/registry.hpp"
#include "damage_system.hpp"

void VitalsSystem::step(float elapsed_ms) {
    registry.vitals.for_each([&](const Entity& entity, Vitals& vitals) {
        // If hunger or thirst is -1, it means that the entity is not affected by that vital and should not decay
        if (vitals.hunger >= 0) {
            vitals.hunger_timer_ms -= elapsed_ms;
            if (vitals.hunger_timer_ms <= 0.f) {
                vitals.hunger = max(0, vitals.hunger - 1);
                vitals.hunger_timer_ms = vitals.hunger_decay_time_ms;

                if (vitals.hunger == 0) {
                    logger.info("Entity %d has taken 1 damage from hunger", entity);
                    DamageSystem::get_instance()->hurt(entity, 1);
                }
            }
        }

        if (vitals.thirst >= 0) {
            vitals.thirst_timer_ms -= elapsed_ms;
            if (vitals.thirst_timer_ms <= 0.f) {
                vitals.thirst = max(0, vitals.thirst - 1);
                vitals.thirst_timer_ms = vitals.thirst_decay_time_ms;

                if (vitals.thirst == 0) {
                    logger.info("Entity %d has taken 1 damage from thirst", entity);
                    DamageSystem::get_instance()->hurt(entity, 1);
                }
            }
        }
    });
}
