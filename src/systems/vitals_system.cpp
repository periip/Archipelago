#include "vitals_system.hpp"

#include <algorithm>

#include "core/ecs/registry.hpp"
#include "core/player.hpp"
#include "damage_system.hpp"

namespace {
constexpr float HEALTH_REGEN_INTERVAL_MS = 20.f * 1000.f;
constexpr int HEALTH_REGEN_AMOUNT = 1;
}  // namespace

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

        const bool has_full_hunger = vitals.hunger >= GlobalPlayer::MAX_HUNGER;
        const bool has_full_thirst = vitals.thirst >= GlobalPlayer::MAX_THIRST;
        const bool can_regen = has_full_hunger && has_full_thirst && registry.healths.has(entity);

        if (!can_regen) {
            vitals.health_regen_timer_ms = 0.f;
            return;
        }

        auto& health = registry.healths.get(entity);
        if (health.hp >= health.max_hp) {
            vitals.health_regen_timer_ms = 0.f;
            return;
        }

        vitals.health_regen_timer_ms += elapsed_ms;
        while (vitals.health_regen_timer_ms >= HEALTH_REGEN_INTERVAL_MS && health.hp < health.max_hp) {
            health.hp = std::min(health.max_hp, health.hp + HEALTH_REGEN_AMOUNT);
            vitals.health_regen_timer_ms -= HEALTH_REGEN_INTERVAL_MS;
        }
    });
}
