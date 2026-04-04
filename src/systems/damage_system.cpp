#include "damage_system.hpp"

#include "../core/ecs/registry.hpp"
#include "../core/player.hpp"
#include "cleanup_system.hpp"
#include "core/ecs/creature_definitions.hpp"
#include "core/event.hpp"
#include "core/game.hpp"
#include "core/map.hpp"
#include "core/randomizer.hpp"
#include "core/sound_engine.hpp"
#include "core/utilities.hpp"
#include "core/world_init.hpp"
#include "render/sprite_handler.hpp"
#include "systems/notification_system.hpp"
#include "tween/keyframes.hpp"

void DamageSystem::initialize(int a_priority) {
    GameSystem::initialize(a_priority);
}

void DamageSystem::step(float dt) {
    if (Game::get_instance()->state != Game::State::PLAYING) {
        return;
    }

    // timer loop for the contacting type of deadly
    registry.deadlys.for_each([&](const Entity& /*e*/, Deadly& deadly) {
        if (deadly.contact_entity.id() == 0) {
            return;
        }
        if (deadly.contact_timer_ms > 0.f) {
            deadly.contact_timer_ms -= dt;
            if (deadly.contact_timer_ms < 0.f) {
                deadly.contact_timer_ms = 0.f;
            }
            return;
        }
        if (!registry.healths.has(deadly.contact_entity)) {
            deadly.contact_entity = Entity();
            deadly.contact_timer_ms = 0.f;
            return;
        }
        if (deadly.contact_entity == g_player.entity() && g_player.dead()) {
            deadly.contact_entity = Entity();
            deadly.contact_timer_ms = 0.f;
            return;
        }
        deadly.contact_timer_ms = deadly.contact_cooldown_ms;
        hurt(deadly.contact_entity, deadly.damage);
    });

    const size_t num_collisions = registry.collisions.size();
    if (num_collisions == 0) {
        return;
    }
    registry.collisions.for_each([&](const Entity& entity, const Collision& collision) {
        const Entity& other = collision.other;

        // contacting type of damage
        if (collision.type == CollisionType::MOVEMENT) {
            if (!registry.deadlys.has(other)) {
                return;
            }
            auto& deadly = registry.deadlys.get(other);
            if (!deadly.damage_player) {
                return;
            }
            if (!(entity == g_player.entity()) || g_player.dead()) {
                return;
            }
            deadly.contact_entity = entity;
            return;
        }

        if (collision.type != CollisionType::ATTACK) {
            return;
        }

        // entity inflicts damage onto other
        // Avoid non-deadly entities hit other entities
        if (!registry.deadlys.has(entity)) {
            return;
        }

        const auto& deadly = registry.deadlys.get(entity);
        if (deadly.contact_only) {
            return;
        }
        // Avoid deadlies hurting entities with no health
        if (!registry.healths.has(other)) {
            return;
        }

        // Check if this deadly is allowed to damage the other item
        if (registry.resource_nodes.has(other)) {
            if (deadly.allowed_items.size() == 0) {
                goto fail_attack;
            }
            // If the first item is "COUNT" they can attack all items
            if (deadly.allowed_items.at(0) != "COUNT" &&
                std::find(deadly.allowed_items.begin(), deadly.allowed_items.end(),
                          registry.resource_nodes.get(other).type) == deadly.allowed_items.end()) {
                goto fail_attack;
            }
            // if this item is TREE, we can then mark the ATTACK tutorial has finished
            if (registry.resource_nodes.get(other).type == "TREE") {
                Game::get_instance()->axe_chopped_log = true;
            }
        }

        // Check if this deadly is allowed to damage the other creature
        if (registry.creatures.has(other)) {
            if (deadly.allowed_creatures.size() == 0) {
                goto fail_attack;
            }
            // If the first item is "COUNT" they can attack all creatures
            if (deadly.allowed_creatures.at(0) != "COUNT" &&
                std::find(deadly.allowed_creatures.begin(), deadly.allowed_creatures.end(),
                          registry.creatures.get(other).type) == deadly.allowed_creatures.end()) {
                goto fail_attack;
            }
        }

        // Check if this deadly is allowed to damage the player
        if (other == g_player.entity() && !deadly.damage_player) {
            return;
        }

        // Ignore incoming damage while the player is in their dead state.
        if (other == g_player.entity() && g_player.dead()) {
            return;
        }

        // ignore things that have iframe
        if (registry.iframes.has(entity)) {
            return;
        } else {
            const float iframe_duration =
                (entity == g_player.entity()) ? DEFAULT_IFRAME_LENGTH_PLAYER : DEFAULT_IFRAME_LENGTH;
            registry.iframes.emplace(entity, iframe_duration);
        }

        if (deadly.owner == g_player.entity() && !registry.player_attackeds.has(entity)) {
            registry.player_attackeds.emplace(entity);
        }
        hurt(other, deadly.damage, &entity);
        return;

    fail_attack:
        assert(deadly.owner.id() != 0);

        if (deadly.owner.id() != g_player.entity().id()) {
            return;
        }

        if (registry.transforms.has(other)) {
            SoundEngine::get_instance()->play_sound_random_positional(
                "hurt/reject", registry.transforms.get(other).position, 50.f, 0.4f);
        }
        if (g_player.active_hotbar_item()) {
            NotificationSystem::get_instance()->create_notification("This tool seems to have no effect here...",
                                                                    *g_player.active_hotbar_item());
        }
        return;
    });
    // clean up to reset the contact since the moving collision would not fire again if player just stay inside cactus
    registry.deadlys.for_each([&](const Entity& /*e*/, Deadly& deadly) {
        if (deadly.contact_entity.id() != 0 && !registry.collisions.has(deadly.contact_entity)) {
            deadly.contact_entity = Entity();
            deadly.contact_timer_ms = 0.f;
        }
    });
}

void DamageSystem::hurt(const Entity& entity, int damage, const Entity* attacker) {
    // guard for player (cannot die after death)
    if (entity == g_player.entity() && g_player.dead()) {
        return;
    }
    // null guard (?) as demanded by clang
    if (attacker == nullptr) {
        return;
    }

    auto& [hp, _] = registry.healths.get(entity);

    if (hp <= 0) {
        return;
    }

    const int hp_after_damage = hp - damage;
    if (attacker != nullptr) {
        logger.info("Entity %d has inflicted %d damage on Entity %d who now has hp %d", attacker->id(), damage,
                    entity.id(), hp_after_damage);
    } else {
        logger.info("Entity %d has taken %d damage and now has hp %d", entity.id(), damage, hp_after_damage);
    }

    hp -= damage;

    // Determine entity type for sounds and item drops
    std::string sound_id = "error";
    if (entity == g_player.entity()) {
        sound_id = "player";
        auto& group = registry.particle_generator_groups.get_or_emplace(entity);
        group.generators.emplace_back("PLAYER_DAMAGE");
    } else if (registry.creatures.has(entity)) {
        const auto& creature = registry.creatures.get(entity);
        sound_id = to_snake_case(std::string(creature_definitions.at(creature.type).name));
        auto& group = registry.particle_generator_groups.get_or_emplace(*attacker);
        for (auto& generator : group.generators) {
            if (generator.type == "SLASH") {
                generator.is_active = true;  // spawn hit particles immediately on next step
                break;
            }
        }
    } else if (registry.resource_nodes.has(entity)) {
        const auto& [type] = registry.resource_nodes.get(entity);
        sound_id = to_snake_case(std::string(item_definitions.at(type).clean_name));
        if (type == "TREE") {
            ParticleGeneratorGroup& group = registry.particle_generator_groups.get_or_emplace(entity);
            const AABB box = registry.colliders.get(entity).box;
            ParticleSpawnParams params;

            // Offset particle spawn to top of tree AABB
            const float max_y = std::max({box.top_left.y, box.top_right.y, box.bottom_left.y, box.bottom_right.y});
            params.spawn_offset = vec2(0.f, max_y * registry.transforms.get(entity).scale.y);
            group.generators.emplace_back("CHOP_TREE", params);
            group.generators.emplace_back("LEAF_SHOWER");
        }
    }

    const auto& entity_transform = registry.transforms.get(entity);
    const auto position = entity_transform.position;

    // The entity has died, handle death behavior
    if (hp <= 0) {
        if (entity == g_player.entity()) {
            g_player.on_death();
            SoundEngine::get_instance()->play_sound_random_positional("death/" + sound_id, position, 50.f, 0.8f);
            return;
        }

        if (registry.death_tweens.has(entity)) {
            create_tween_entity(entity, true, registry.death_tweens.get(entity).frames);
        }

        // Play its death sound
        SoundEngine::get_instance()->play_sound_random_positional("death/" + sound_id, position, 50.f, 0.8f);

        if (registry.creatures.has(entity)) {
            // Trigger death animation  loot + cleanup deferred to ai_system once animation finishes
            const AIContext ctx{entity,
                                registry.creatures.get(entity),
                                registry.transforms.get(entity),
                                registry.motions.get(entity),
                                {},
                                0.f,
                                0.f};
            AIHelpers::set_dying(ctx);
        } else {
            // Non-creature entities (resource nodes etc.) drop and clean up immediately as before
            drop_loot_and_cleanup(entity, position);
        }
    } else {
        // Play its hurt sound
        SoundEngine::get_instance()->play_sound_random_positional("hurt/" + sound_id, position, 50.f, 0.4f);
        // Apply a short red flash on hurt
        if (!registry.tweens.has(entity)) {
            registry.tweens.emplace(entity, false, TweenKeyframes::colour_flash(250.f, vec4(1.f, 0.f, 0.f, 1.f)));
        }
    }
}

void DamageSystem::drop_loot_and_cleanup(const Entity& entity, const vec2& position) {
    auto drop_item = [&](const ItemType& item_type, const std::string& item_sound_id) {
        vec2 scatter_pos = position;
        for (int attempt = 0; attempt < 20; ++attempt) {
            const float angle = Randomizer::get_random_float(0.f, 2 * M_PI);
            const float distance = Randomizer::get_random_float(1.0f, 2.5f);
            const vec2 candidate = position + vec2(cos(angle) * distance, sin(angle) * distance);
            const float half_size = 0.1f / 2;
            if (!Map::get_instance()->is_collidable(AABB(half_size, half_size, half_size, half_size),
                                                    Transform(candidate))) {
                scatter_pos = candidate;
                break;
            }
        }
        create_ground_item(item_type, scatter_pos, item_sound_id);
    };

    const auto& entity_transform = registry.transforms.get(entity);
    if (registry.loot_tables.has(entity)) {
        const auto& loot = registry.loot_tables.get(entity);
        for (const auto& drop : loot.drops) {
            if (Randomizer::get_random_float(0.f, 1.f) > drop.chance) {
                continue;
            }
            const int count = Randomizer::get_random_int(drop.min, drop.max);
            const std::string item_sound_id = to_snake_case(std::string(item_definitions[drop.item].clean_name));
            for (int i = 0; i < count; ++i) {
                drop_item(drop.item, item_sound_id);
            }
        }
    }

    if (registry.creatures.has(entity)) {
        const auto& creature = registry.creatures.get(entity);
        const auto& def = creature_definitions.at(creature.type);

        for (const auto& drop : def.drops) {
            if (Randomizer::get_random_float(0.f, 1.f) > drop.chance) {
                continue;
            }

            const int count = Randomizer::get_random_int(drop.min, drop.max);
            const std::string item_sound = to_snake_case(std::string(item_definitions[drop.item].clean_name));
            for (int i = 0; i < count; ++i) {
                drop_item(drop.item, item_sound);
            }
        }
    }

    CleanupSystem::to_remove.insert(entity);
    logger.info(format("Entity %d has died.", entity.id()));
}

std::string DamageSystem::get_system_name() {
    return "DamageSystem";
}
