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
    const std::filesystem::path file_path(filename);
    const std::filesystem::path parent_path = file_path.parent_path();

    if (!std::filesystem::exists(parent_path)) {
        logger.info("Creating directories for config file: " + parent_path.string());
        std::error_code ec;
        if (!std::filesystem::create_directories(parent_path, ec)) {
            logger.fatal("Failed to create directories for config file: " + parent_path.string() + " - " +
                         ec.message());
            return false;
        }
    }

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
