#include "logger.hpp"

#include <cassert>
#include <chrono>
#include <iostream>
#include <string>

LoggerLevel Logger::get_logger_level() {
    return logging_level;
}

std::string Logger::logger_level_to_string(LoggerLevel logger_level) {
    switch (logger_level) {
        case LoggerLevel::Trace:
            return "TRACE";
        case LoggerLevel::Debug:
            return "DEBUG";
        case LoggerLevel::Info:
            return "INFO";
        case LoggerLevel::Warn:
            return "WARN";
        case LoggerLevel::Error:
            return "ERROR";
        case LoggerLevel::Fatal:
            return "FATAL";
    }
    assert(false && "Unkown logger level");
    return "UNKNOWN";  // Shouldn't reach here
}

inline void Logger::log(const std::string& msg,
                        LoggerLevel message_log_level = LoggerLevel::Info) {
    if (message_log_level < logging_level) {
        return;
    }

    auto now = std::chrono::system_clock::now();
    auto t = std::chrono::system_clock::to_time_t(now);
    auto tm = *std::localtime(&t);
    char buffer[32];
    std::strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", &tm);

    std::cerr << buffer << " [" << logger_level_to_string(message_log_level)
              << "] " << logger_name << ": " << msg << std::endl;
}

void Logger::trace(const std::string& msg) {
    log(msg, LoggerLevel::Trace);
}

void Logger::debug(const std::string& msg) {
    log(msg, LoggerLevel::Debug);
}

void Logger::info(const std::string& msg) {
    log(msg, LoggerLevel::Info);
}

void Logger::warn(const std::string& msg) {
    log(msg, LoggerLevel::Warn);
}

void Logger::error(const std::string& msg) {
    log(msg, LoggerLevel::Error);
}

void Logger::fatal(const std::string& msg) {
    log(msg, LoggerLevel::Fatal);
}
