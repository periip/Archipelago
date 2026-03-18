#pragma once

enum class WeatherType { CLEAR, CLOUDY, RAIN, COUNT };

enum class TideState { LOW, INCREASING, HIGH, DECREASING, COUNT };

enum class TimeOfDay : char { DAWN, MORNING, AFTERNOON, DUSK, NIGHT, MIDNIGHT, COUNT };

constexpr float DAY_DURATION_MS = 1000.f * 60.f * 2.f;  // 2 minutes

struct WorldTime {
    float day_duration_ms = DAY_DURATION_MS;
    float time_ms = 0.0f;
    int day = 1;

    float day_progress_ms = 0.0f;

    WeatherType todays_weather = WeatherType::CLEAR;

    TideState tide = TideState::LOW;
    float current_tide = 0.0f;
};

inline constexpr std::array<std::pair<float, float>, static_cast<size_t>(TimeOfDay::COUNT)> TIME_OF_DAY_INTERVALS = {
    {{0.15f, 0.25f},
     {0.25f, 0.4f},
     {0.4f, 0.65f},
     {0.65f, 0.75f},
     {0.75f, 0.9f},
     {0.9f, 1.f}}};  // Intervals for each time of day, as a percentage of the day cycle
