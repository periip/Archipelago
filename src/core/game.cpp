#include "game.hpp"

#include "core/config.hpp"
#include "ecs/registry.hpp"

bool Game::save(const std::string& path) {
    Config cfg(path);

    // Serialize the game state
    /*
     * 1. Literal game state
     * 2. System state
     */
    // Serialize all entities in the world
    for (const Entity& e : registry.saveables.entities) {
        for (const auto ci : registry.get_all_components()) {
            // Skip any components this entity doesn't have
            if (!ci->has(e)) {
                continue;
            }

            // Serialize any components this entity does have that are serializable
            if (json j = ci->serialize(e)) {
            }
        }
    }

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
