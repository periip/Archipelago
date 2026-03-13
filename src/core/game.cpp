#include "game.hpp"

#include <systems/demo_system.hpp>

#include "core/common.hpp"
#include "core/config.hpp"
#include "core/ecs/registry.hpp"
#include "core/ecs/serialization.hpp"
#include "event.hpp"
#include "player.hpp"

Game::Game() {
    logger = Logger("Game", LoggerCategory::Core);

    key_listener_id = on_key_pressed.listen(this, &Game::on_key);

    current_island = IslandType::STARTER;
}

void Game::on_key(const int key, int, const int action, int) {
    if (action != GLFW_PRESS) {
        return;
    }

    switch (key) {
        case GLFW_KEY_F7:
            save(save_path("debug.json"));
            break;
        case GLFW_KEY_F8:
            load(save_path("debug.json"));
            break;
        case GLFW_KEY_F9:
            switch_islands(IslandType::STARTER, "debug.json");
            break;
        case GLFW_KEY_F10:
            switch_islands(IslandType::DESERT, "debug.json");
            break;
        default:
            break;
    }
}

bool Game::save(const std::string& path) {
    json data;

    // Serialize the game state
    json game_data;

    // World state
    game_data["world"] = world;
    game_data["physical_time"] = physical_time;
    game_data["time_scale"] = time_scale;
    game_data["current_island"] = static_cast<int>(current_island);

    // Tutorial state
    json tutorial_data;
    tutorial_data["tutorial_complete"] = tutorial_complete;
    tutorial_data["tutorial_goals"] = tutorial_goals;
    tutorial_data["axe_crafted"] = axe_crafted;
    tutorial_data["axe_attack_hints_spawned"] = axe_attack_hints_spawned;
    tutorial_data["hotbar_scroll_hint_dismissed"] = hotbar_scroll_hint_dismissed;
    game_data["tutorial"] = tutorial_data;

    data["game"] = game_data;

    // Serialize the player state
    json player_data;
    player_data["has_seen"] = g_player.has_seen;
    player_data["available_recipe"] = g_player.available_recipe;
    player_data["equipable_slots"] = g_player.equipable_slots;
    player_data["attack_cooldown_ms"] = g_player.attack_cooldown_ms;
    player_data["last_direction"] = g_player.last_direction;

    data["player"] = player_data;
    save_island(find_island_path(path));

    // Save to the file!
    Config cfg(data);
    const bool saved = cfg.save(path);

    if (saved) {
        logger.info("Game saved to %s", path);
    } else {
        logger.error("Failed to save game to %s", path);
    }

    logger.info("Game saved to %s", path);

    return true;
}

bool Game::save_island(const std::string& path) {
    json data;
    const unsigned int p_id = g_player._entity.id();

    // Serialize all entities in the world
    json entities_json;
    for (const Entity& e : registry.saveables.entities) {
        for (const auto ci : registry.get_all_components()) {
            // Skip any components this entity doesn't have
            if (!ci->has(e)) {
                continue;
            }

            // If struct is empty we will just seralize its existence
            if (ci->component_size() == sizeof(EmptyStruct)) {
                entities_json[std::to_string(e.id())][ci->get_component_name()] = true;
                continue;
            }

            // Serialize any components this entity does have that are serializable
            if (const json j = ci->serialize(e); !j.is_null()) {
                entities_json[std::to_string(e.id())][ci->get_component_name()] = j;
            }
        }
    }
    data["entities"] = entities_json;

    data["player_entity"] = p_id;

    Config cfg(data);
    const bool saved = cfg.save(path);

    if (saved) {
        logger.info("Island saved to %s", path);
    } else {
        logger.error("Failed to save island to %s", path);
    }

    return true;
}

std::unordered_map<unsigned int, Entity> Game::load_island(const std::string& path, bool skip_player) {
    Config cfg(path);
    json data = cfg.to_json();

    const unsigned int p_id = g_player._entity.id();
    const unsigned int s_id = (data.contains("player_entity")) ? static_cast<unsigned int>(data["player_entity"]) : 0;

    // Clear existing saveable entities
    const std::vector<Entity> to_remove = registry.saveables.entities;
    for (const Entity& e : to_remove) {
        if (skip_player && e.id() == p_id) {
            continue;
        }
        registry.remove_all_components_of(e);
    }

    // Entities
    // Each saved entity is assigned a new entity which must be mapped from the old entity for components with entity
    // references to be deserialized properly. This requires two passes: one to create entities and populate the
    // mapping, and another to deserialize components using the mapping.
    std::unordered_map<unsigned int, Entity> id_map;
    g_load_id_map = &id_map;

    if (data.contains("entities")) {
        const json& entities_json = data["entities"];

        // First pass: Create entities and populate the mapping
        for (auto& [id_str, components] : entities_json.items()) {
            const unsigned int old_id = std::stoul(id_str);
            if (skip_player && old_id == p_id) {
                id_map[old_id] = g_player._entity;
                continue;
            } else {
                const Entity new_entity;  // Generates a new unique ID
                id_map[old_id] = new_entity;
                if (old_id == s_id && !skip_player) {
                    g_player._entity = new_entity;
                }
            }
        }

        // Second pass: Deserialize components
        auto all_containers = registry.get_all_components();
        for (auto& [id_str, components] : entities_json.items()) {
            const unsigned int old_id = std::stoul(id_str);
            if (skip_player && old_id == p_id) {
                continue;
            }
            const Entity new_entity = id_map[old_id];

            for (auto& [comp_name, comp_json] : components.items()) {
                // Find the container for this component
                bool found = false;
                for (auto* container : all_containers) {
                    if (comp_name == container->get_component_name()) {
                        container->deserialize(new_entity, comp_json);
                        found = true;
                        break;
                    }
                }

                if (!found) {
                    logger.warn("Unknown component '%s' for entity %u during load", comp_name.c_str(), old_id);
                }
            }
        }
    }

    logger.info("Island loaded from %s", path);

    // temporary stopgap against duplicating players
    // i have no clue why that error occurs
    for (const Entity& e : registry.player_characters.entities) {
        if (skip_player) {
            if (g_player._entity.id() != e.id()) {
                registry.remove_all_components_of(e);
            }
        }
    }

    return id_map;
}

void Game::switch_islands(const IslandType& switch_to, const std::string& path) {
    if (switch_to != current_island) {
        save_island(save_path(find_island_path(path)));
        current_island = switch_to;
        load_island(save_path(find_island_path(path)), true);
        g_load_id_map = nullptr;
    }
}

bool Game::load(const std::string& path) {
    Config cfg(path);
    json data = cfg.to_json();

    if (data.is_null()) {
        logger.error("Failed to load game from %s: JSON is null", path);
        return false;
    }

    std::unordered_map<unsigned int, Entity> id_map;

    // Game state
    if (data.contains("game")) {
        const json& game_data = data["game"];
        world = game_data.value("world", WorldTime());
        physical_time = game_data.value("physical_time", 0.f);
        time_scale = game_data.value("time_scale", 1.f);
        current_island = static_cast<IslandType>(game_data.value("current_island", 0));

        id_map = load_island(find_island_path(path));

        if (game_data.contains("tutorial")) {
            // Delete any existing tutorial hint entities to prevent duplicates or orphaned hints
            for (int i = 0; i < static_cast<int>(TutorialGoalId::COUNT); ++i) {
                registry.remove_all_components_of(
                    Game::get_instance()->tutorial_goals[static_cast<TutorialGoalId>(i)].hint_entity);
            }

            const json& tutorial_data = game_data["tutorial"];
            tutorial_complete = tutorial_data.value("tutorial_complete", false);
            tutorial_goals = tutorial_data.value("tutorial_goals", std::map<TutorialGoalId, TutorialGoal>());
            axe_crafted = tutorial_data.value("axe_crafted", false);
            axe_attack_hints_spawned = tutorial_data.value("axe_attack_hints_spawned", false);
            hotbar_scroll_hint_dismissed = tutorial_data.value("hotbar_scroll_hint_dismissed", false);

            // Respawn missing tutorial items
            for (int i = 0; i < static_cast<int>(TutorialGoalId::COUNT); ++i) {
                auto& goal = tutorial_goals[static_cast<TutorialGoalId>(i)];
                goal.hint_entity = Entity();
                // We set all goals to not active and the tutorial system will retrigger them if they're not complete
                goal.active = false;
            }
            // Try to spawn WASD tutorial items
            DemoSystem::get_instance()->tutorial();
        }
    }

    // Player state
    if (data.contains("player")) {
        const json& player_data = data["player"];
        g_player.has_seen = player_data.value("has_seen", std::unordered_set<ItemType>());
        g_player.available_recipe = player_data.value("available_recipe", std::unordered_set<ItemType>());
        g_player.equipable_slots = player_data.value("equipable_slots", std::vector<ItemType>());
        g_player.attack_cooldown_ms = player_data.value("attack_cooldown_ms", 0.f);
        g_player.last_direction = player_data.value("last_direction", glm::vec2{0.f, 1.f});
    }

    g_load_id_map = nullptr;

    logger.info("Game loaded from %s", path);

    return true;
}

std::string Game::find_island_path(const std::string& path) {
    std::stringstream tosplit(path);
    const char delim = '.';
    std::string save_name;
    getline(tosplit, save_name, delim);

    return save_name + "_" + island_name[current_island] + ".json";
}
