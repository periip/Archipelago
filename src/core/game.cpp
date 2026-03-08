#include "game.hpp"

#include "core/config.hpp"
#include "ecs/registry.hpp"

bool Game::save(const std::string& path) {
    Config cfg(path);
    json data;

    // Serialize the game state
    /*
     * 1. Literal game state
     * 2. System state
     */
    json game_data;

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
            if (json j = ci->serialize(e)) {
                entities_json[std::to_string(e.id())][ci->get_component_name()] = j;
            }
        }
    }
    data["entities"] = entities_json;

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
    return true;
}
