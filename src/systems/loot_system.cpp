#include "loot_system.hpp"

#include "core/ecs/registry.hpp"
#include "core/logger.hpp"
#include "core/map.hpp"
#include "core/randomizer.hpp"
#include "core/world_init.hpp"

void LootSystem::initialize(const int a_priority) {
    GameSystem::initialize(a_priority);
    logger = Logger("LootSystem", LoggerCategory::System);
}

void LootSystem::step(float /*dt*/) {
    // TODO(Leave)(Alex): For now, I just copy code form DamageSystem, refactoring is needed later
    auto drop_item = [&](const vec2 position, const ItemType& item_type, const std::string& item_sound_id) {
        vec2 scatter_pos = position;
        for (int attempt = 0; attempt < 20; ++attempt) {
            const float angle = Randomizer::get_random_float(0.f, 2 * M_PI);
            const float distance = Randomizer::get_random_float(1.0f, 5.0f);
            const vec2 candidate = position + vec2(cos(angle) * distance, sin(angle) * distance);
            const float half_size = 0.1f / 2;
            if (!Map::get_instance()->is_collidable(AABB(half_size, half_size), Transform(candidate))) {
                scatter_pos = candidate;
                break;
            }
        }
        create_ground_item(item_type, scatter_pos, item_sound_id);
    };

    std::vector<Entity> clear_list;

    registry.interacteds.for_each([&](const Entity& entity, const auto&) {
        if (!registry.loot_tables.has(entity)) {
            return;
        }

        const auto& loot = registry.loot_tables.get(entity);

        const vec2 position = registry.transforms.get(entity).position;
        for (const auto& drop : loot.drops) {
            if (Randomizer::get_random_float(0.f, 1.f) > drop.chance) {
                continue;
            }
            const int count = Randomizer::get_random_int(drop.min, drop.max);
            const std::string item_sound_id = to_snake_case(std::string(item_definitions[drop.item].clean_name));
            for (int i = 0; i < count; ++i) {
                drop_item(position, drop.item, item_sound_id);
            }
        }

        clear_list.push_back(entity);
    });

    for (const Entity& entity : clear_list) {
        registry.remove_all_components_of(entity);
    }
}

std::string LootSystem::get_system_name() {
    return "LootSystem";
}
