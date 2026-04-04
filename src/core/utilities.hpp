#pragma once
#include <filesystem>
#include <string>

/**
 * @brief Given an absolute path and an absolute path prefix, trim the path with
 * the prefix
 *
 * @param path
 * @param prefix
 * @return std::string
 */
std::string trim_path_prefix(const std::filesystem::path& path, const std::filesystem::path& prefix);

std::string config_path(const std::string& name);

std::string save_path(const std::string& name);

std::string shader_path(const std::string& name);

std::string texture_path(const std::string& name);

std::string sound_path(const std::string& name);

std::string music_path(const std::string& name);

std::string font_path(const std::string& name);

std::string assets_path();

std::string mesh_path(const std::string& name);

std::string to_lower_case(const std::string& word);

std::string to_snake_case(const std::string& word);

std::string to_upper_case(const std::string& word);
