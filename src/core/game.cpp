#include "game.hpp"

#include "core/config.hpp"

bool Game::save(const std::string& path) {
    Config cfg(path);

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
