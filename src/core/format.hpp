#pragma once

#include <cassert>
#include <memory>
#include <string>

/**
 * @brief Formats a string similar to sprintf but returns modern std::string
 * Referenced from
 * https://stackoverflow.com/questions/2342162/stdstring-formatting-like-sprintf.
 *
 * @tparam Args
 * @param format
 * @param args
 * @return std::string
 */
template <typename... Args>
inline std::string format(const std::string& format, Args... args) {
    int size_s = std::snprintf(nullptr, 0, format.c_str(), args...) +
                 1;  // Extra space for '\0'
    assert(size_s > 0 &&
           "String format error (render a string with non-positive size)");

    auto size = static_cast<size_t>(size_s);
    std::unique_ptr<char[]> buf(new char[size]);
    std::snprintf(buf.get(), size, format.c_str(), args...);
    return std::string(buf.get(), buf.get() + size - 1);
}
