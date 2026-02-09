#pragma once

enum class WeatherType { CLEAR = 0, CLOUDY = 1, RAIN = 2 };

enum class TideState { LOW = 1, INCREASING = 2, HIGH = 3, DECREASING = 4 };

constexpr float DAY_DURATION_MS = 1000.f * 60.f * 2.f;  // 2 minutes

struct WorldTime {
    float day_duration_ms = DAY_DURATION_MS;  // 2 minutes
    float time_ms = 0.0f;                     // time into a day
    int day = 1;

    float day_progress_ms = 0.0f;

    WeatherType todays_weather = WeatherType::CLEAR;

    TideState tide = TideState::LOW;
    float current_tide = 0.0f;
};
