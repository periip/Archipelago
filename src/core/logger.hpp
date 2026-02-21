#pragma once

#include <cassert>
#include <cstdint>
#include <initializer_list>
#include <string>

#include "format.hpp"

enum class LoggerLevel { Trace, Debug, Info, Warn, Error, Fatal };

enum class LoggerCategory : std::uint32_t {
    None = 0,
    Core = 1u << 0,
    System = 1u << 1,
    Render = 1u << 2,
    Player = 1u << 3,
    Config = 1u << 4,
    All = Core | System | Render | Player | Config
};

constexpr LoggerCategory operator|(LoggerCategory lhs, LoggerCategory rhs) {
    return static_cast<LoggerCategory>(static_cast<std::uint32_t>(lhs) | static_cast<std::uint32_t>(rhs));
}

constexpr LoggerCategory operator&(LoggerCategory lhs, LoggerCategory rhs) {
    return static_cast<LoggerCategory>(static_cast<std::uint32_t>(lhs) & static_cast<std::uint32_t>(rhs));
}

inline LoggerCategory& operator|=(LoggerCategory& lhs, LoggerCategory rhs) {
    lhs = lhs | rhs;
    return lhs;
}

/**
 * @brief Construct a new Logger. Should load logging level from config file
 * in the future.
 *
 * @param logger_name Name of the logger
 * @param logger_level Logging level of the logger
 */
class Logger {
    LoggerLevel logging_level;
    LoggerCategory logging_category;
    std::string logger_name;

    static LoggerCategory active_categories;

    void log(const std::string& msg, LoggerLevel message_log_level = LoggerLevel::Info);

    static LoggerCategory set_active_categories(std::initializer_list<LoggerCategory> categories);

public:
    Logger() : logging_level(LoggerLevel::Debug), logging_category(LoggerCategory::Core), logger_name("default") {}

    Logger(const std::string& a_logger_name, LoggerCategory a_logger_category,
           LoggerLevel a_logger_level = LoggerLevel::Debug) :
        logging_level(a_logger_level),
        logging_category(a_logger_category),
        logger_name(a_logger_name) {}

    static std::string logger_level_to_string(LoggerLevel logger_level);

    static std::string logger_category_to_string(LoggerCategory logger_category);

    template <typename... Categories>
    static LoggerCategory set_active_categories(Categories... categories) {
        return set_active_categories({categories...});
    }

    LoggerLevel get_logger_level();

    template <typename... Args, size_t N>
    void trace(const char (&fmt)[N], Args... args) {
        log(format(fmt, args...), LoggerLevel::Trace);
    }

    template <size_t N>
    void trace(const char (&msg)[N]) {
        log(msg, LoggerLevel::Trace);
    }

    void trace(const std::string& msg) {
        log(msg, LoggerLevel::Trace);
    }

    template <typename... Args, size_t N>
    void debug(const char (&fmt)[N], Args... args) {
        log(format(fmt, args...), LoggerLevel::Debug);
    }

    template <size_t N>
    void debug(const char (&msg)[N]) {
        log(msg, LoggerLevel::Debug);
    }

    void debug(const std::string& msg) {
        log(msg, LoggerLevel::Debug);
    }

    template <typename... Args, size_t N>
    void info(const char (&fmt)[N], Args... args) {
        log(format(fmt, args...), LoggerLevel::Info);
    }

    template <size_t N>
    void info(const char (&msg)[N]) {
        log(msg, LoggerLevel::Info);
    }

    void info(const std::string& msg) {
        log(msg, LoggerLevel::Info);
    }

    template <typename... Args, size_t N>
    void warn(const char (&fmt)[N], Args... args) {
        log(format(fmt, args...), LoggerLevel::Warn);
    }

    template <size_t N>
    void warn(const char (&msg)[N]) {
        log(msg, LoggerLevel::Warn);
    }

    void warn(const std::string& msg) {
        log(msg, LoggerLevel::Warn);
    }

    template <typename... Args, size_t N>
    void error(const char (&fmt)[N], Args... args) {
        log(format(fmt, args...), LoggerLevel::Error);
    }

    template <size_t N>
    void error(const char (&msg)[N]) {
        log(msg, LoggerLevel::Error);
    }

    void error(const std::string& msg) {
        log(msg, LoggerLevel::Error);
    }

    template <typename... Args, size_t N>
    void fatal(const char (&fmt)[N], Args... args) {
        log(format(fmt, args...), LoggerLevel::Fatal);
    }

    template <size_t N>
    void fatal(const char (&msg)[N]) {
        log(msg, LoggerLevel::Fatal);
    }

    void fatal(const std::string& msg) {
        log(msg, LoggerLevel::Fatal);
    }
};
