#include "time_system.hpp"

#include "cleanup_system.hpp"
#include "core/ecs/entity.hpp"
#include "core/ecs/registry.hpp"
#include "core/randomizer.hpp"
#include "systems/game_system.hpp"

namespace {
constexpr vec4 DAWN_COLOUR = {1.0f, 0.6f, 0.3f, 1.0f};
constexpr vec4 DAY_COLOUR = {1.0f, 1.0f, 1.0f, 1.0f};
constexpr vec4 DUSK_COLOUR = {1.0f, 0.5f, 0.2f, 1.0f};
constexpr vec4 NIGHT_COLOUR = {0.05f, 0.05f, 0.15f, 1.0f};
}  // namespace

void TimeSystem::initialize(int a_priority) {
    GameSystem::initialize(a_priority);
    new_day();
}

void TimeSystem::step(float elapsed_ms) {
    Game::get_instance()->world.time_ms += elapsed_ms;

    // new day
    if (Game::get_instance()->world.time_ms >= Game::get_instance()->world.day_duration_ms) {
        Game::get_instance()->world.time_ms -= Game::get_instance()->world.day_duration_ms;
        Game::get_instance()->world.day += 1;
        new_day();
    }

    Game::get_instance()->world.day_progress_ms =
        Game::get_instance()->world.time_ms / Game::get_instance()->world.day_duration_ms;

    update_tides(elapsed_ms);

    // Process entities with a lifespan
    registry.lifespans.for_each([elapsed_ms](const Entity& entity, auto& lifespan) {
        lifespan.ms -= elapsed_ms;
        if (lifespan.ms <= 0.f) {
            CleanupSystem::to_remove.insert(entity);
        }
    });
}

void TimeSystem::new_day() {
    logger.info("New day has started");
    randomize_weather();
}

void TimeSystem::update_tides(float /*elapsed_ms*/) {
    const float tide_cycle_duration = Game::get_instance()->world.day_duration_ms / 2.0f;

    const float tide_time = std::fmod(Game::get_instance()->world.time_ms, tide_cycle_duration);
    const float tide_progress = tide_time / tide_cycle_duration;

    Game::get_instance()->world.current_tide = tide_progress;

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

    if (new_tide_state != Game::get_instance()->world.tide) {
        Game::get_instance()->world.tide = new_tide_state;
        switch (Game::get_instance()->world.tide) {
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
            default:
                logger.error("Invalid Tide");
                break;
        }
    }
}

void TimeSystem::randomize_weather() {
    const int random_value = Randomizer::get_random_int(0, 100);

    if (random_value < 50) {
        logger.info("Weather is Clear");
        Game::get_instance()->world.todays_weather = WeatherType::CLEAR;
    } else if (random_value < 80) {
        logger.info("Weather is Cloudy");
        Game::get_instance()->world.todays_weather = WeatherType::CLOUDY;
    } else {
        logger.info("Weather is Rainy");
        Game::get_instance()->world.todays_weather = WeatherType::RAIN;
    }
}

std::string TimeSystem::tide_to_string() const {
    switch (Game::get_instance()->world.tide) {
        case TideState::LOW:
            return "Low";
        case TideState::INCREASING:
            return "Rising";
        case TideState::HIGH:
            return "High";
        case TideState::DECREASING:
            return "Falling";
        default:
            return "Unknown";
    }
}

float TimeSystem::get_time_percentage() const {
    return Game::get_instance()->world.time_ms / Game::get_instance()->world.day_duration_ms;
}

bool TimeSystem::is_time_of_day(const TimeOfDay time_of_day) const {
    const float time_percentage = get_time_percentage();
    const auto& range = TIME_OF_DAY_INTERVALS[static_cast<size_t>(time_of_day)];
    if (range.first < range.second) {
        return range.first <= time_percentage && time_percentage < range.second;
    }
    return !(range.second <= time_percentage && time_percentage < range.first);
}

glm::vec4 TimeSystem::get_ambient_colour() const {
    glm::vec4 base_colour, next_colour;

    if (is_time_of_day(TimeOfDay::DAWN)) {
        base_colour = DAWN_COLOUR;
        next_colour = DAY_COLOUR;
    } else if (is_time_of_day(TimeOfDay::MORNING) || is_time_of_day(TimeOfDay::AFTERNOON)) {
        base_colour = DAY_COLOUR;
        next_colour = DUSK_COLOUR;
    } else if (is_time_of_day(TimeOfDay::DUSK)) {
        base_colour = DUSK_COLOUR;
        next_colour = NIGHT_COLOUR;
    } else {
        base_colour = NIGHT_COLOUR;
        next_colour = DAWN_COLOUR;
    }

    const float time_percentage = get_time_percentage();
    return glm::mix(base_colour, next_colour, time_percentage);
}

std::string TimeSystem::get_system_name() {
    return "TimeSystem";
}
