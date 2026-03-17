#pragma once

enum class WeatherType { CLEAR, CLOUDY, RAIN, COUNT };

enum class TideState { LOW, INCREASING, HIGH, DECREASING, COUNT };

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
