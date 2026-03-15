#include "utilities.hpp"

#include <filesystem>
#include <project_path.hpp>

namespace {
std::string base_path(const std::string& path) {
    // Try to find the path relative to the executable for releases
    if (std::filesystem::exists(path) || std::filesystem::exists(std::filesystem::path(path).parent_path())) {
        return path;
    }
    return std::string(PROJECT_SOURCE_DIR) + path;
}
}  // namespace

std::string trim_path_prefix(const std::filesystem::path& path, const std::filesystem::path& prefix) {
    auto left_it = path.begin();
    auto right_it = prefix.begin();
    for (; left_it != path.end() && right_it != prefix.end(); left_it++, right_it++) {
        if (*left_it != *right_it) {
            break;
        }
    }

    if (left_it == path.end()) {
        return "";
    }

    auto ret = (*left_it).string();
    left_it++;
    while (left_it != path.end()) {
        ret += "/" + (*left_it).string();
        left_it++;
    }
    return ret;
}

std::string config_path(const std::string& name) {
    return base_path("configs/" + name);
}

std::string save_path(const std::string& name) {
    return base_path("saves/" + name);
}

std::string shader_path(const std::string& name) {
    return base_path("shaders/" + name);
}

std::string texture_path(const std::string& name) {
    return base_path("assets/textures/" + name);
}

std::string sound_path(const std::string& name) {
    return base_path("assets/sounds/" + name);
}

std::string music_path(const std::string& name) {
    return base_path("assets/music/" + name);
}

std::string font_path(const std::string& name) {
    return base_path("assets/fonts/" + name);
}

std::string assets_path() {
    return base_path("assets/");
}

std::string mesh_path(const std::string& name) {
    return base_path("assets/meshes/" + name);
}

std::string to_lower_case(const std::string& word) {
    std::string result = word;

    std::transform(result.begin(), result.end(), result.begin(), [](unsigned char c) { return std::tolower(c); });

    return result;
}

std::string to_snake_case(const std::string& word) {
    std::string result = word;

    std::transform(result.begin(), result.end(), result.begin(),
                   [](unsigned char c) { return c == ' ' ? '_' : std::tolower(c); });

    return result;
}
