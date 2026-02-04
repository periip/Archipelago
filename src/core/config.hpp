#pragma once

#include <cassert>
#include <fstream>
#include <nlohmann/json.hpp>
#include <string>

#include "common.hpp"
#include "format.hpp"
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
    T get_internal(const json& ref, std::string& node, const std::string& key,
                   const Args&... args) {
        if (!ref.contains(key)) {
            logger.fatal(format("File %s config key %s not found",
                                filename.c_str(), node.c_str()));
            assert(false);
        }
        const json& nxt = ref.value(key, json{});
        node += "." + key;
        return get_internal<T>(nxt, node, args...);
    }

    template <class T>
    T get_internal(const json& ref, std::string& node, const std::string& key) {
        if (!ref.contains(key)) {
            logger.fatal(format("File %s config key %s not found",
                                filename.c_str(), node.c_str()));
            assert(false);
        }
        return ref[key].get<T>();
    }

    template <class T, typename... Args>
    std::optional<T> get_optional_internal(const json& ref, std::string& node,
                                           const std::string& key,
                                           const Args&... args) {
        if (!ref.contains(key)) {
            logger.warn(
                format("File %s config key %s not found, returning null",
                       filename.c_str(), node.c_str()));
            return std::optional<T>();
        }
        const json& nxt = ref.value(key, json{});
        node += "." + key;
        return get_internal<T>(nxt, node, args...);
    }

    template <class T>
    std::optional<T> get_optional_internal(const json& ref, std::string& node,
                                           const std::string& key) {
        if (!ref.contains(key)) {
            logger.warn(
                format("File %s config key %s not found, returning null",
                       filename.c_str(), node.c_str()));
            return std::optional<T>();
        }
        return ref[key].get<T>();
    }

public:
    Config() {}

    Config(const std::string& filename) : filename(filename) {
        std::ifstream file(filename);
        if (!file.is_open()) {
            logger.fatal("Could not open config file: " + filename);
            assert(false);
        }

        data = json::parse(file);

        file.close();
    }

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

    json to_json() {
        return data;
    }
};
