#include "config.hpp"

#include <fstream>

Logger Config::logger("Config", LoggerCategory::Config);

Config::Config(std::string a_filename) : filename(std::move(a_filename)) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        logger.fatal("Could not open config file: " + filename);
        throw false;
        // assert(false);
    }

    data = json::parse(file);

    file.close();
}

bool Config::save(const std::string& filename) {
    std::ofstream file(filename, std::ios::trunc);
    if (!file.is_open()) {
        logger.fatal("Could not open config file: " + filename);
        return false;
    }

    const std::string text = data.dump(4);
    file << text;
    file.flush();

    if (!file) {
        logger.fatal("Failed to write config file: " + filename);
        return false;
    }

    return true;
}
