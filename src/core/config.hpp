#pragma once

#include <nlohmann/json.hpp>

#include "logger.hpp"

using json = nlohmann::json;

/**
 * @brief A JSON config class which automatically loads config files using the
 * filename provided.
 *
 */
class Config {
    static Logger logger;
    std::string filename;
    json data;

    // https://www.reddit.com/r/cpp_questions/comments/rlptyj/comment/hppt4jp/
    template <class T, typename... Args>
    T get_internal(const json& ref, std::string& node, const std::string& key, const Args&... args) {
        if (!ref.contains(key)) {
            logger.fatal("File %s config key %s not found", filename, node);
            assert(false);
        }
        const json& nxt = ref.value(key, json{});
        node += "." + key;
        return get_internal<T>(nxt, node, args...);
    }

    template <class T>
    T get_internal(const json& ref, std::string& node, const std::string& key) {
        if (!ref.contains(key)) {
            logger.fatal("File %s config key %s not found", filename, node);
            assert(false);
        }
        return ref[key].get<T>();
    }

    template <class T, typename... Args>
    std::optional<T> get_optional_internal(const json& ref, std::string& node, const std::string& key,
                                           const Args&... args) {
        if (!ref.contains(key)) {
            logger.debug("File %s config key %s not found, returning null", filename, node);
            return std::optional<T>();
        }
        const json& nxt = ref.value(key, json{});
        node += "." + key;
        return get_optional_internal<T>(nxt, node, args...);
    }

    template <class T>
    std::optional<T> get_optional_internal(const json& ref, std::string& node, const std::string& key) {
        if (!ref.contains(key)) {
            logger.debug("File %s config key %s not found, returning null", filename, node);
            return std::optional<T>();
        }
        return ref[key].get<T>();
    }

public:
    Config() = default;

    explicit Config(std::string a_filename);

    explicit Config(json a_data) : data(std::move(a_data)) {}

    template <class T, typename... Args>
    T get(const std::string& key, const Args&... args) {
        std::string placeholder(key);
        return get_internal<T>(data, placeholder, key, args...);
    }

    template <class T, typename... Args>
    std::optional<T> get_optional(const std::string& key, const Args&... args) {
        std::string placeholder(key);
        return get_optional_internal<T>(data, placeholder, key, args...);
    }

    bool save(const std::string& filename);

    json to_json() {
        return data;
    }
};
