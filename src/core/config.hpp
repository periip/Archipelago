#pragma once
#include <cassert>
#include <fstream>
#include <nlohmann/json.hpp>
#include <string>

#include "common.hpp"
#include "logger.hpp"

using json = nlohmann::json;

/**
 * @brief A JSON config class which automatically loads config files using the
 * filename provided.
 *
 */
class Config {
    static Logger logger;
    json data;

public:
    Config(const std::string& filename) {
        std::ifstream file(filename);
        if (!file.is_open()) {
            logger.fatal("Could not open config file: " + filename);
            assert(false);
        }

        data = json::parse(file);

        file.close();
    }

    /**
     * @brief Get a config value by key.
     *
     * @tparam T The type of the config value. Defaults to json.
     * @param key The config key.
     * @return T The config value.
     */
    template <class T = json>
    T get(std::string key) {
        auto val = data[key];
        if (val.is_null()) {
            logger.fatal("Config key not found: " + key);
            assert(false);
        }
        return val.get<T>();
    }

    template <class T = json>
    T get(std::string key, T default_value) {
        return data.value<T>(key, default_value);
    }
};
