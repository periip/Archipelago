#pragma once

#include <cassert>
#include <fstream>
#include <string>

/**
 * @brief Given an absolute path and an absolute path prefix, trim the path with
 * the prefix
 *
 * @param path
 * @param prefix
 * @return std::string
 */
inline std::string trim_path_prefix(const std::filesystem::path& path,
                                    const std::filesystem::path& prefix) {
    auto left_it = path.begin();
    auto right_it = prefix.begin();
    for (; left_it != path.end() && right_it != prefix.end();
         left_it++, right_it++) {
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
