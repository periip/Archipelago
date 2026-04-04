#include "loot_system.hpp"

#include "cleanup_system.hpp"
#include "core/ecs/registry.hpp"
#include "core/logger.hpp"
#include "core/map.hpp"
#include "core/player.hpp"
#include "core/randomizer.hpp"
#include "core/sound_engine.hpp"
#include "core/utilities.hpp"
#include "core/world_init.hpp"
#include "systems/notification_system.hpp"

void LootSystem::initialize(const int a_priority) {
    GameSystem::initialize(a_priority);
    logger = Logger("LootSystem", LoggerCategory::System);
}

void LootSystem::step(float /*dt*/) {
    auto drop_item = [&](const vec2 position, const ItemType& item_type, const std::string& item_sound_id) {
        const vec2 scatter_pos = find_scatter_position(position, 1.0f, 5.0f);
        create_ground_item(item_type, scatter_pos, item_sound_id);
    };

    registry.interacteds.for_each([&](const Entity& entity, const auto&) {
        if (registry.water_sources.has(entity)) {
            auto& vitals = registry.vitals.get(g_player.entity());

            if (g_player.has_items("EMPTY_BOTTLE")) {
                g_player.remove_items("EMPTY_BOTTLE", 1);
                g_player.add_items("WATER_BOTTLE", 1);
                SoundEngine::get_instance()->play_sound("misc/drink", 0.5f);
                NotificationSystem::create_notification("Water Bottle");
            } else {
                // drink directly
                vitals.thirst = std::min(GlobalPlayer::MAX_THIRST, vitals.thirst + 5);
                SoundEngine::get_instance()->play_sound("misc/drink", 0.5f);
            }

            registry.interacteds.remove(entity);
            return;
        }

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

        CleanupSystem::get_instance()->to_remove.insert(entity);
    });
}

std::string LootSystem::get_system_name() {
    return "LootSystem";
}
