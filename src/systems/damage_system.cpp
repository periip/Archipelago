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
#include "core/world_init.hpp"
#include "render/sprite_handler.hpp"
#include "tween/keyframes.hpp"

void DamageSystem::initialize(int a_priority) {
    GameSystem::initialize(a_priority);
}

void DamageSystem::step(float /*dt*/) {
    if (Game::get_instance()->state != Game::State::PLAYING) {
        return;
    }

    const size_t num_collisions = registry.collisions.size();
    if (num_collisions == 0) {
        return;
    }
    registry.collisions.for_each([&](const Entity& entity, const Collision& collision) {
        if (collision.type != CollisionType::ATTACK) {
            return;
        }

        const Entity& other = collision.other;

        // entity inflicts damage onto other
        // Avoid non-deadly entities hit other entities
        if (!registry.deadlys.has(entity)) {
            return;
        }
        // Avoid deadlies hurting entities with no health
        if (!registry.healths.has(other)) {
            return;
        }

        const auto& deadly = registry.deadlys.get(entity);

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
        return;
    });
}

void DamageSystem::hurt(const Entity& entity, int damage, const Entity* attacker) {
    auto& [hp, _] = registry.healths.get(entity);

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

        // Apply its tween
        if (registry.death_tweens.has(entity)) {
            create_tween_entity(entity, true, registry.death_tweens.get(entity).frames);
        }

        // scatter + spawn lambda
        // auto drop_item = [&](const ItemType& item_type, const std::string& item_sound_id) {
        //     vec2 scatter_pos = position;
        //     for (int attempt = 0; attempt < 20; ++attempt) {
        //         const float angle = Randomizer::get_random_float(0.f, 2 * M_PI);
        //         const float distance = Randomizer::get_random_float(1.0f, 2.5f);
        //         const vec2 candidate = position + vec2(cos(angle) * distance, sin(angle) * distance);
        //         const float half_size = 0.1f / 2;
        //         if (!Map::get_instance()->is_collidable(AABB(half_size, half_size, half_size, half_size), candidate))
        //         {
        //             scatter_pos = candidate;
        //             break;
        //         }
        //     }
        //     create_ground_item(item_type, scatter_pos, item_sound_id);
        // };

        // // type + fixed count drop
        // if (registry.loot_tables.has(entity)) {
        //     const auto& loot = registry.loot_tables.get(entity);
        //     for (const auto& drop : loot.drops) {
        //         if (Randomizer::get_random_float(0.f, 1.f) > drop.chance) {
        //             continue;
        //         }
        //         const int count = Randomizer::get_random_int(drop.min, drop.max);
        //         const std::string item_sound_id = to_snake_case(std::string(item_definitions[drop.item].clean_name));
        //         for (int i = 0; i < count; ++i) {
        //             drop_item(drop.item, item_sound_id);
        //         }
        //     }
        // }

        // // chance + count range drops
        // if (registry.creatures.has(entity)) {
        //     const auto& creature = registry.creatures.get(entity);
        //     const auto& def = creature_definitions[creature.type];
        //     for (const auto& drop : def.drops) {
        //         if (Randomizer::get_random_float(0.f, 1.f) > drop.chance) {
        //             continue;
        //         }
        //         const int count = Randomizer::get_random_int(drop.min, drop.max);
        //         const std::string item_sound_id = to_snake_case(std::string(item_definitions[drop.item].clean_name));
        //         for (int i = 0; i < count; ++i) {
        //             drop_item(drop.item, item_sound_id);
        //         }
        //     }
        // }

        // // reduce count of creature
        // if (registry.creatures.has(entity)) {
        //     CreatureSystem::get_instance()->decrement_count(registry.creatures.get(entity).type);
        // }

        // Play its death sound
        SoundEngine::get_instance()->play_sound_random_positional("death/" + sound_id, position, 50.f, 0.8f);
        // Mark it for cleanup
        // if (registry.creatures.has(entity)) {
        //     auto visual_entity = Entity();
        //     registry.transforms.insert(visual_entity, entity_transform);
        //     registry.sprites.emplace(visual_entity, registry.sprites.get(entity));
        //     registry.tweens.emplace(visual_entity, true, TweenKeyframes::death_fade(3000.f));
        // }
        // CleanupSystem::to_remove.insert(entity);
        // logger.info(format("Entity %d has died.", entity.id()));

        if (registry.creatures.has(entity)) {
            // Trigger death animation — loot + cleanup deferred to ai_system once animation finishes
            AIContext ctx{entity,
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
            if (!Map::get_instance()->is_collidable(AABB(half_size, half_size, half_size, half_size), candidate)) {
                scatter_pos = candidate;
                break;
            }
        }
        create_ground_item(item_type, scatter_pos, item_sound_id);
    };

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
        const auto& def = creature_definitions[creature.type];
        for (const auto& drop : def.drops) {
            if (Randomizer::get_random_float(0.f, 1.f) > drop.chance) {
                continue;
            }
            const int count = Randomizer::get_random_int(drop.min, drop.max);
            const std::string item_sound_id = to_snake_case(std::string(item_definitions[drop.item].clean_name));
            for (int i = 0; i < count; ++i) {
                drop_item(drop.item, item_sound_id);
            }
        }
        CreatureSystem::get_instance()->decrement_count(registry.creatures.get(entity).type);
        auto visual_entity = Entity();
        registry.transforms.insert(visual_entity, registry.transforms.get(entity));
        registry.sprites.emplace(visual_entity, registry.sprites.get(entity));
        registry.tweens.emplace(visual_entity, true, TweenKeyframes::death_fade(3000.f));
    }

    CleanupSystem::to_remove.insert(entity);
    logger.info(format("Entity %d has died.", entity.id()));
}

std::string DamageSystem::get_system_name() {
    return "DamageSystem";
}
