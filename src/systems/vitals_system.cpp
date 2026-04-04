#include "vitals_system.hpp"

#include <algorithm>

#include "core/ecs/registry.hpp"
#include "core/player.hpp"
#include "damage_system.hpp"
#include "player_control_system.hpp"

namespace {
constexpr float HEALTH_REGEN_INTERVAL_MS = 20.f * 1000.f;
constexpr int HEALTH_REGEN_AMOUNT = 1;
constexpr float MIN_REGEN_PERCENT = 0.8f;   // Minimum percentage of combined vitals to regen health
constexpr float MIN_SPRINT_PERCENT = 0.4f;  // Minimum percentage of combined vitals to allow sprinting
constexpr float SPRINT_VITAL_DECAY = 2.f;   // Multiplier for vital decay rate when sprinting
}  // namespace

void VitalsSystem::decay(const float elapsed_ms, const Entity& entity, Vitals& vitals, const float decay_rate) {
    // If hunger or thirst is -1, it means that the entity is not affected by that vital and should not decay
    const float decay_amount = elapsed_ms * decay_rate;
    if (vitals.hunger >= 0) {
        vitals.hunger_timer_ms -= decay_amount;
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
        vitals.thirst_timer_ms -= decay_amount;
        if (vitals.thirst_timer_ms <= 0.f) {
            vitals.thirst = max(0, vitals.thirst - 1);
            vitals.thirst_timer_ms = vitals.thirst_decay_time_ms;

            if (vitals.thirst == 0) {
                logger.info("Entity %d has taken 1 damage from thirst", entity);
                DamageSystem::get_instance()->hurt(entity, 1);
            }
        }
    }
}

void VitalsSystem::try_regen(const float elapsed_ms, const Entity& entity, Vitals& vitals,
                             const float vitals_percentage) {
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
}

void VitalsSystem::step(float elapsed_ms) {
    registry.vitals.for_each([&](const Entity& entity, Vitals& vitals) {
        const int normalized_hunger = vitals.hunger >= 0 ? vitals.hunger : GlobalPlayer::MAX_HUNGER;
        const int normalized_thirst = vitals.thirst >= 0 ? vitals.thirst : GlobalPlayer::MAX_THIRST;
        const int combined_vitals = normalized_hunger + normalized_thirst;
        const int max_combined_vitals = GlobalPlayer::MAX_HUNGER + GlobalPlayer::MAX_THIRST;
        const float vitals_percentage = static_cast<float>(combined_vitals) / max_combined_vitals;
        float decay_rate = 1.f;

        // Determine if the player can sprint and if they are decay the vitals faster.
        if (entity == g_player.entity()) {
            const bool can_sprint = vitals_percentage >= MIN_SPRINT_PERCENT;
            g_player.can_sprint = can_sprint;
            if (can_sprint && PlayerControlSystem::get_instance()->is_sprinting()) {
                decay_rate = SPRINT_VITAL_DECAY;
            }
        }

        decay(elapsed_ms, entity, vitals, decay_rate);
        try_regen(elapsed_ms, entity, vitals, vitals_percentage);
    });
}
