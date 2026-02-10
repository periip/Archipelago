#include "logger.hpp"

#include <cassert>
#include <chrono>
#include <ctime>
#include <iostream>
#include <string>

LoggerCategory Logger::active_categories = LoggerCategory::All;

LoggerCategory Logger::set_active_categories(
        std::initializer_list<LoggerCategory> categories) {
    LoggerCategory combined = LoggerCategory::None;
    for (LoggerCategory const category : categories) {
        combined |= category;
    }
    active_categories = combined;
    return active_categories;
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
        case LoggerCategory::All:
            return "ALL";
    }
    assert(false && "Unknown logger category");
}

void Logger::log(const std::string &msg, LoggerLevel message_log_level) {
    if ((active_categories & logging_category) == LoggerCategory::None) {
        return;
    }

    if (message_log_level < logging_level) {
        return;
    }

    auto now = std::chrono::system_clock::now();
    auto t = std::chrono::system_clock::to_time_t(now);
    auto tm = *std::localtime(&t);
    char buffer[32];
    std::strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", &tm);

    std::cerr << buffer << " [" << logger_level_to_string(message_log_level)
              << " (" << logger_category_to_string(this->logging_category) << ")] " << logger_name << ": " << msg
              << "\n";
}

void Logger::trace(const std::string &msg) {
    log(msg, LoggerLevel::Trace);
}

void Logger::debug(const std::string &msg) {
    log(msg, LoggerLevel::Debug);
}

void Logger::info(const std::string &msg) {
    log(msg, LoggerLevel::Info);
}

void Logger::warn(const std::string &msg) {
    log(msg, LoggerLevel::Warn);
}

void Logger::error(const std::string &msg) {
    log(msg, LoggerLevel::Error);
}

void Logger::fatal(const std::string &msg) {
    log(msg, LoggerLevel::Fatal);
}
