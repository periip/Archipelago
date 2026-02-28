#include "time_system.hpp"

#include <cmath>

#include "core/ecs/entity.hpp"
#include "core/ecs/registry.hpp"
#include "systems/game_system.hpp"

void TimeSystem::initialize(int a_priority) {
    GameSystem::initialize(a_priority);
    new_day();
}

void TimeSystem::step(float elapsed_ms) {
    world.time_ms += elapsed_ms;

    // new day
    if (world.time_ms >= world.day_duration_ms) {
        world.time_ms -= world.day_duration_ms;
        world.day += 1;
        new_day();
    }

    world.day_progress_ms = world.time_ms / world.day_duration_ms;

    update_tides(elapsed_ms);

    // Process entities with a lifespan
    std::vector<Entity> to_remove;
    to_remove.reserve(registry.lifespans.size());
    registry.lifespans.for_each([elapsed_ms, &to_remove](const Entity& entity, auto& lifespan) {
        lifespan.ms -= elapsed_ms;
        if (lifespan.ms <= 0.f) {
            to_remove.push_back(entity);
        }
    });

    for (auto& entity : to_remove) {
        registry.remove_all_components_of(entity);
    }
}

void TimeSystem::new_day() {
    logger.info("New day has started");
    randomize_weather();
}

void TimeSystem::update_tides(float /*elapsed_ms*/) {
    const float tide_cycle_duration = world.day_duration_ms / 2.0f;

    const float tide_time = std::fmod(world.time_ms, tide_cycle_duration);
    const float tide_progress = tide_time / tide_cycle_duration;

    world.current_tide = tide_progress;

    TideState new_tide_state;
    if (tide_progress < 0.25f) {
        new_tide_state = TideState::INCREASING;
    } else if (tide_progress < 0.5f) {
        new_tide_state = TideState::HIGH;
    } else if (tide_progress < 0.75f) {
        new_tide_state = TideState::DECREASING;
    } else {
        new_tide_state = TideState::LOW;
    }

    if (new_tide_state != world.tide) {
        world.tide = new_tide_state;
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

void TimeSystem::randomize_weather() {
    const int random_value = Randomizer::get_random_int(0, 100);

    if (random_value < 50) {
        logger.info("Weather is Clear");
        world.todays_weather = WeatherType::CLEAR;
    } else if (random_value < 80) {
        logger.info("Weather is Cloudy");
        world.todays_weather = WeatherType::CLOUDY;
    } else {
        logger.info("Weather is Rainy");
        world.todays_weather = WeatherType::RAIN;
    }
}

float TimeSystem::get_time_percentage() {
    return world.time_ms / world.day_duration_ms;
}

std::string TimeSystem::get_system_name() {
    return "TimeSystem";
}
