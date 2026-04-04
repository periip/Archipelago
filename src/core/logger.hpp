#pragma once

#include <cassert>
#include <cstdint>
#include <initializer_list>
#include <string>

#include "format.hpp"

#ifndef ARCHI_DEBUG
#define ARCHI_DEBUG 0
#endif

enum class LoggerLevel { Trace, Debug, Info, Warn, Error, Fatal };

enum class LoggerCategory : std::uint32_t {
    None = 0,
    Core = 1u << 0,
    System = 1u << 1,
    Render = 1u << 2,
    Player = 1u << 3,
    Config = 1u << 4,
    Puzzle = 1u << 5,
    Creature = 1u << 6,
    All = Core | System | Render | Player | Config | Puzzle | Creature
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
    static LoggerLevel active_logging_level;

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

    static LoggerLevel set_active_logger_level(LoggerLevel level);

    static LoggerLevel get_active_logger_level() {
        return active_logging_level;
    }

    LoggerLevel get_logger_level();

    template <typename... Args, size_t N>
    void trace(const char (&fmt)[N], Args... args) {
#if ARCHI_DEBUG
        log(format(fmt, args...), LoggerLevel::Trace);
#endif
    }

    template <size_t N>
    void trace(const char (&msg)[N]) {
#if ARCHI_DEBUG
        log(msg, LoggerLevel::Trace);
#endif
    }

    void trace(const std::string& msg) {
#if ARCHI_DEBUG
        log(msg, LoggerLevel::Trace);
#endif
    }

    template <typename... Args, size_t N>
    void debug(const char (&fmt)[N], Args... args) {
#if ARCHI_DEBUG
        log(format(fmt, args...), LoggerLevel::Debug);
#endif
    }

    template <size_t N>
    void debug(const char (&msg)[N]) {
#if ARCHI_DEBUG
        log(msg, LoggerLevel::Debug);
#endif
    }

    void debug(const std::string& msg) {
#if ARCHI_DEBUG
        log(msg, LoggerLevel::Debug);
#endif
    }

    template <typename... Args, size_t N>
    void info(const char (&fmt)[N], Args... args) {
#if ARCHI_DEBUG
        log(format(fmt, args...), LoggerLevel::Info);
#endif
    }

    template <size_t N>
    void info(const char (&msg)[N]) {
#if ARCHI_DEBUG
        log(msg, LoggerLevel::Info);
#endif
    }

    void info(const std::string& msg) {
#if ARCHI_DEBUG
        log(msg, LoggerLevel::Info);
#endif
    }

    template <typename... Args, size_t N>
    void warn(const char (&fmt)[N], Args... args) {
#if ARCHI_DEBUG
        log(format(fmt, args...), LoggerLevel::Warn);
#endif
    }

    template <size_t N>
    void warn(const char (&msg)[N]) {
#if ARCHI_DEBUG
        log(msg, LoggerLevel::Warn);
#endif
    }

    void warn(const std::string& msg) {
#if ARCHI_DEBUG
        log(msg, LoggerLevel::Warn);
#endif
    }

    template <typename... Args, size_t N>
    void error(const char (&fmt)[N], Args... args) {
#if ARCHI_DEBUG
        log(format(fmt, args...), LoggerLevel::Error);
#endif
    }

    template <size_t N>
    void error(const char (&msg)[N]) {
#if ARCHI_DEBUG
        log(msg, LoggerLevel::Error);
#endif
    }

    void error(const std::string& msg) {
#if ARCHI_DEBUG
        log(msg, LoggerLevel::Error);
#endif
    }

    template <typename... Args, size_t N>
    void fatal(const char (&fmt)[N], Args... args) {
#if ARCHI_DEBUG
        log(format(fmt, args...), LoggerLevel::Fatal);
#endif
    }

    template <size_t N>
    void fatal(const char (&msg)[N]) {
#if ARCHI_DEBUG
        log(msg, LoggerLevel::Fatal);
#endif
    }

    void fatal(const std::string& msg) {
#if ARCHI_DEBUG
        log(msg, LoggerLevel::Fatal);
#endif
    }
};
