#pragma once

#include <cassert>
#include <memory>
#include <string>

// Helper function to convert std::string to const char* for formatting
// Referenced from
// https://stackoverflow.com/questions/61237882/how-to-invoke-c-str-for-stdstring-variadic-template-parameters
template <typename T>
inline decltype(auto) format_forward(const T& t) {
    return t;
}

template <>
inline decltype(auto) format_forward(const std::string& t) {
    return t.c_str();
}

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
inline std::string format(const std::string& format, const Args&... args) {
    // Extra +1 space for '\0'
    int size_s = std::snprintf(nullptr, 0, format.c_str(), format_forward(args)...) + 1;
    assert(size_s > 0 && "String format error (render a string with non-positive size)");

    auto size = static_cast<size_t>(size_s);
    std::unique_ptr<char[]> buf(new char[size]);
    std::snprintf(buf.get(), size, format.c_str(), format_forward(args)...);
    return std::string(buf.get(), buf.get() + size - 1);
}
