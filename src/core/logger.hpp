#pragma once

#include <cassert>
#include <string>

#include "singleton.hpp"

enum class LoggerLevel { Trace, Debug, Info, Warn, Error, Fatal };

/**
 * @brief Construct a new Logger. Should load logging level from config file
 * in the future.
 *
 * @param logger_name Name of the logger
 * @param logger_level Logging level of the logger
 */
class Logger {
    LoggerLevel logging_level;
    std::string logger_name;

    void log(const std::string& msg, LoggerLevel message_log_level);

public:
    Logger() : logging_level(LoggerLevel::Debug), logger_name("default") {}

    Logger(const std::string& logger_name,
           LoggerLevel logger_level = LoggerLevel::Debug)
        : logging_level(logger_level), logger_name(logger_name) {}

    static std::string logger_level_to_string(LoggerLevel logger_level);
    LoggerLevel get_logger_level();
    void trace(const std::string& msg);
    void debug(const std::string& msg);
    void info(const std::string& msg);
    void warn(const std::string& msg);
    void error(const std::string& msg);
    void fatal(const std::string& msg);
};
