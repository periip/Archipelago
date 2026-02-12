#include "world_time_system.hpp"

#include <cmath>

#include "systems/game_system.hpp"

Logger WorldTimeSystem::logger("TimeSystem", LoggerCategory::System);

void WorldTimeSystem::initialize(int a_priority) {
    GameSystem::initialize(a_priority);
    logger.info("Initializing WorldTimeSystem");
    newDay();
}

void WorldTimeSystem::step(float elapsed_ms) {
    world.time_ms += elapsed_ms;

    // new day
    if (world.time_ms >= world.day_duration_ms) {
        world.time_ms -= world.day_duration_ms;
        world.day += 1;
        newDay();
    }

    world.day_progress_ms = world.time_ms / world.day_duration_ms;

    updateTides(elapsed_ms);
}

void WorldTimeSystem::newDay() {
    logger.info("New day has started");
    randomizeWeather();
}

void WorldTimeSystem::updateTides(float /*elapsed_ms*/) {
    const float tideCycleDuration = world.day_duration_ms / 2.0f;

    const float tideTime = std::fmod(world.time_ms, tideCycleDuration);
    const float tideProgress = tideTime / tideCycleDuration;

    world.current_tide = tideProgress;

    TideState newTideState;
    if (tideProgress < 0.25f) {
        newTideState = TideState::INCREASING;
    } else if (tideProgress < 0.5f) {
        newTideState = TideState::HIGH;
    } else if (tideProgress < 0.75f) {
        newTideState = TideState::DECREASING;
    } else {
        newTideState = TideState::LOW;
    }

    if (newTideState != world.tide) {
        world.tide = newTideState;
        switch (world.tide) {
            case TideState::INCREASING:
                logger.info("Tide Rising");
                break;
            case TideState::HIGH:
                logger.info("High Tide");
                break;
            case TideState::DECREASING:
                logger.info("Tide Falling");
                break;
            case TideState::LOW:
                logger.info("Low Tide");
                break;
        }
    }
}

void WorldTimeSystem::randomizeWeather() {
    const int randomValue = Randomizer::get_random_int(0, 100);

    if (randomValue < 50) {
        logger.info("Weather is Clear");
        world.todays_weather = WeatherType::CLEAR;
    } else if (randomValue < 80) {
        logger.info("Weather is Cloudy");
        world.todays_weather = WeatherType::CLOUDY;
    } else {
        logger.info("Weather is Rainy");
        world.todays_weather = WeatherType::RAIN;
    }
}

float WorldTimeSystem::get_time_percentage() {
    return world.time_ms / world.day_duration_ms;
}
