#include "game.hpp"

#include "core/config.hpp"
#include "core/ecs/registry.hpp"
#include "core/ecs/serialization.hpp"
#include "event.hpp"
#include "player.hpp"

Game::Game() {
    logger = Logger("Game", LoggerCategory::Core);

    key_listener_id = on_key_pressed.listen(this, &Game::on_key);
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
        default:
            break;
    }
}

bool Game::save(const std::string& path) {
    json data;

    // Serialize the game state
    json game_data;

    // 1. World state
    game_data["world"] = world;
    game_data["physical_time"] = physical_time;
    game_data["time_scale"] = time_scale;

    // 2. Tutorial state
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

    data["player"] = player_data;

    // Serialize all entities in the world
    json entities_json;
    for (const Entity& e : registry.saveables.entities) {
        for (const auto ci : registry.get_all_components()) {
            // Skip any components this entity doesn't have
            if (!ci->has(e)) {
                continue;
            }

            // If struct is empty we will just seralize its existence
            if (ci->component_size() == sizeof(Saveable)) {
                entities_json[std::to_string(e.id())][ci->get_component_name()] = {};
                continue;
            }

            // Serialize any components this entity does have that are serializable
            if (const json j = ci->serialize(e); !j.is_null()) {
                entities_json[std::to_string(e.id())][ci->get_component_name()] = j;
            }
        }
    }
    data["entities"] = entities_json;

    // Save to the file!
    Config cfg(data);
    cfg.save(path);

    logger.info("Game saved to %s", path);

    return true;
}

bool Game::load(const std::string& path) {
    Config cfg(path);
    json data = cfg.to_json();

    for (auto& [key, val] : data.items()) {
        // First we iterate through each saved entity
        for (auto& [component_name, component] : val.items()) {
            // Then for each saved entity we iterate through its components and create it.
        }
    }

    logger.info("Game loaded from %s", path);

    return true;
}
