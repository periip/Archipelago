#pragma once

enum class WeatherType { CLEAR = 0, CLOUDY = 1, RAIN = 2 };

enum class TideState { LOW = 1, INCREASING = 2, HIGH = 3, DECREASING = 4 };

struct WorldTime {
    typedef float Seconds;
    typedef int Days;

    Seconds dayDuration = 30000.0f;
    Seconds time = 0.0f;  // time into a day
    Days day = 1;

    Seconds dayProgress = 0.0f;

    WeatherType todaysWeather = WeatherType::CLEAR;

    TideState tide = TideState::LOW;
    float currentTide = 0.0f;
};
