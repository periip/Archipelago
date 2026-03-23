#include "logger.hpp"

#include <chrono>
#include <ctime>
#include <iostream>

LoggerCategory Logger::active_categories = LoggerCategory::All;
LoggerLevel Logger::active_logging_level = LoggerLevel::Trace;

LoggerCategory Logger::set_active_categories(std::initializer_list<LoggerCategory> categories) {
    LoggerCategory combined = LoggerCategory::None;
    for (const LoggerCategory category : categories) {
        combined |= category;
    }
    active_categories = combined;
    return active_categories;
}

LoggerLevel Logger::set_active_logger_level(LoggerLevel level) {
    active_logging_level = level;
    return active_logging_level;
}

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
    assert(false && "Unknown logger level");
    return "UNKNOWN";
}

std::string Logger::logger_category_to_string(LoggerCategory logger_category) {
    switch (logger_category) {
        case LoggerCategory::None:
            return "NONE";
        case LoggerCategory::Core:
            return "CORE";
        case LoggerCategory::System:
            return "SYSTEM";
        case LoggerCategory::Render:
            return "RENDER";
        case LoggerCategory::Player:
            return "PLAYER";
        case LoggerCategory::Config:
            return "CONFIG";
        case LoggerCategory::Puzzle:
            return "PUZZLE";
        case LoggerCategory::Creature:
            return "CREATURE";
        case LoggerCategory::All:
            return "ALL";
    }
    assert(false && "Unknown logger category");
    return "UNKNOWN";
}

void Logger::log(const std::string& msg, LoggerLevel message_log_level) {
    if ((active_categories & logging_category) == LoggerCategory::None) {
        return;
    }

    const LoggerLevel effective_level = active_logging_level > logging_level ? active_logging_level : logging_level;
    if (message_log_level < effective_level) {
        return;
    }

    auto now = std::chrono::system_clock::now();
    auto t = std::chrono::system_clock::to_time_t(now);
    auto tm = *std::localtime(&t);
    char buffer[32];
    std::strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", &tm);

    std::cerr << buffer << " [" << logger_level_to_string(message_log_level) << " ("
              << logger_category_to_string(this->logging_category) << ")] " << logger_name << ": " << msg << "\n";
}
