#pragma once

enum class WeatherType { CLEAR, CLOUDY, RAIN, COUNT };

enum class TideState { LOW, INCREASING, HIGH, DECREASING, COUNT };

enum class TimeOfDay : char { DAWN, DAY, DUSK, NIGHT, COUNT };

constexpr float DAY_DURATION_MS = 1000.f * 60.f * 5.f;  // 5 minutes

struct WorldTime {
    float day_duration_ms = DAY_DURATION_MS;
    float time_ms = DAY_DURATION_MS * 0.5f;
    int day = 1;

    float day_progress_ms = 0.5f;
    TimeOfDay time_of_day = TimeOfDay::DAY;

    WeatherType todays_weather = WeatherType::CLEAR;

    TideState tide = TideState::LOW;
    float current_tide = 0.0f;
};

inline constexpr std::array<std::pair<float, float>, static_cast<size_t>(TimeOfDay::COUNT)> TIME_OF_DAY_INTERVALS = {
    {{0.25f, 0.35f},
     {0.35f, 0.70f},
     {0.70f, 0.80f},
     {0.80f, 0.25f}}};  // Intervals for each time of day, as a percentage of the day cycle
