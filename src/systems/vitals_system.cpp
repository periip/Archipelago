#include "vitals_system.hpp"

#include <algorithm>

#include "core/ecs/registry.hpp"
#include "core/player.hpp"
#include "damage_system.hpp"

namespace {
constexpr float HEALTH_REGEN_INTERVAL_MS = 20.f * 1000.f;
constexpr int HEALTH_REGEN_AMOUNT = 1;
constexpr float MIN_REGEN_PERCENT = 0.8f;  // Minimum percentage of combined vitals to regen health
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

        const int normalized_hunger = vitals.hunger >= 0 ? vitals.hunger : GlobalPlayer::MAX_HUNGER;
        const int normalized_thirst = vitals.thirst >= 0 ? vitals.thirst : GlobalPlayer::MAX_THIRST;
        const int combined_vitals = normalized_hunger + normalized_thirst;
        const int max_combined_vitals = GlobalPlayer::MAX_HUNGER + GlobalPlayer::MAX_THIRST;
        const float vitals_percentage = static_cast<float>(combined_vitals) / max_combined_vitals;

        const bool can_regen = (vitals_percentage >= MIN_REGEN_PERCENT) && registry.healths.has(entity);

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
