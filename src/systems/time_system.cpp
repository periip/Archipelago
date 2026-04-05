#include "time_system.hpp"

#include <iomanip>

#include "cleanup_system.hpp"
#include "core/ecs/entity.hpp"
#include "core/ecs/registry.hpp"
#include "core/player.hpp"
#include "core/randomizer.hpp"
#include "core/sound_engine.hpp"
#include "core/world_time.hpp"
#include "systems/game_system.hpp"

namespace {
constexpr vec4 DAWN_COLOUR = {1.0f, 0.6f, 0.3f, 1.0f};
constexpr vec4 DAY_COLOUR = {1.0f, 1.0f, 1.0f, 1.0f};
constexpr vec4 DUSK_COLOUR = {1.0f, 0.5f, 0.2f, 1.0f};
constexpr vec4 NIGHT_COLOUR = {0.1f, 0.1f, 0.2f, 1.0f};

constexpr size_t AMBIENT_INTERVAL_COUNT = TIME_OF_DAY_INTERVALS.size();
const std::array<vec4, AMBIENT_INTERVAL_COUNT> AMBIENT_COLOURS = {DAWN_COLOUR, DAY_COLOUR, DUSK_COLOUR, NIGHT_COLOUR};

constexpr float wrap_cycle_distance(const float from, const float to) {
    return (to >= from) ? (to - from) : (1.0f - from + to);
}

constexpr float midpoint_wrapped(const float start, const float end) {
    const float midpoint = start + (wrap_cycle_distance(start, end) * 0.5f);
    return (midpoint >= 1.0f) ? (midpoint - 1.0f) : midpoint;
}

const std::array<float, AMBIENT_INTERVAL_COUNT> AMBIENT_CENTRES = [] {
    std::array<float, AMBIENT_INTERVAL_COUNT> centres{};
    for (size_t i = 0; i < AMBIENT_INTERVAL_COUNT; ++i) {
        const auto& interval = TIME_OF_DAY_INTERVALS[i];
        centres[i] = midpoint_wrapped(interval.first, interval.second);
    }
    return centres;
}();
const std::unordered_map<std::string, float> MUSIC_VOLUMES = {{"forest_day", 0.06f},
                                                              {"forest_night", 0.07f},
                                                              {"desert_day", 0.06f},
                                                              {"desert_night", 0.06f},
                                                              {"maze_ambience", 0.5f}};

const std::unordered_map<std::string, int> MUSIC_CROSSFADE = {{"forest_day", 5000},
                                                              {"forest_night", 5000},
                                                              {"desert_day", 5000},
                                                              {"desert_night", 5000},
                                                              {"maze_ambience", 2000}};

const std::vector<std::string> ISLAND_TRACKS = [] {
    std::vector<std::string> tracks;
    for (const auto& [key, _] : MUSIC_VOLUMES) {
        tracks.push_back(key);
    }
    return tracks;
}();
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

    update_time_of_day();
    update_music();
    update_tides(elapsed_ms);

    // Process entities with a lifespan
    registry.lifespans.for_each([elapsed_ms](const Entity& entity, auto& lifespan) {
        lifespan.ms -= elapsed_ms;
        if (lifespan.ms <= 0.f) {
            CleanupSystem::to_remove.insert(entity);
        }
    });

    // Tick down iframes
    registry.iframes.for_each([elapsed_ms](const Entity& entity, auto& iframe) {
        iframe.duration -= elapsed_ms;
        if (iframe.duration <= 0.f) {
            registry.iframes.remove(entity);
        }
    });
}

void TimeSystem::new_day() {
    logger.info("New day has started");
    randomize_weather();
}

void TimeSystem::update_time_of_day() {
    const auto tp = get_time_percentage();
    for (size_t i = 0; i < TIME_OF_DAY_INTERVALS.size(); i++) {
        const auto& range = TIME_OF_DAY_INTERVALS[i];
        bool in_range = false;
        if (range.first < range.second) {
            in_range = tp >= range.first && tp < range.second;
        } else {
            // Wrapping range (e.g., 0.85 to 0.10)
            in_range = tp >= range.first || tp < range.second;
        }

        if (in_range) {
            Game::get_instance()->world.time_of_day = static_cast<TimeOfDay>(i);
            return;
        }
    }
}

void TimeSystem::update_music() {
    const float player_x = g_player.transform().position.x;
    const bool on_desert_island = player_x > 2960.f;  // when the player has just reached the desert island

    const auto time_of_day = Game::get_instance()->world.time_of_day;
    const bool is_night = (time_of_day == TimeOfDay::NIGHT);

    // Determine which track should be playing
    std::string target_track;
    if (g_player.in_region("DesertMaze")) {
        target_track = "maze_ambience";
    } else if (on_desert_island) {
        target_track = is_night ? "desert_night" : "desert_day";
    } else {
        target_track = is_night ? "forest_night" : "forest_day";
    }

    // Only transition if the track actually changed
    const std::string curr_track = SoundEngine::get_instance()->get_current_music_track();
    const bool is_island_track =
        std::find(ISLAND_TRACKS.begin(), ISLAND_TRACKS.end(), curr_track) != ISLAND_TRACKS.end();
    if ((target_track != curr_track && is_island_track) || curr_track == "") {
        m_current_track = target_track;
        auto* se = SoundEngine::get_instance();

        int crossfade = 5000;
        if (MUSIC_CROSSFADE.find(target_track) != MUSIC_CROSSFADE.end()) {
            crossfade = MUSIC_CROSSFADE.at(target_track);
        }

        se->crossfade_music(target_track, crossfade);  // 5 seconds of fading time
        if (MUSIC_VOLUMES.find(target_track) != MUSIC_VOLUMES.end()) {
            se->set_music_volume(MUSIC_VOLUMES.at(target_track));
        }
    }
    SoundEngine::get_instance()->update_music_transition();  // tick the pending fade-in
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
    return Game::get_instance()->world.time_of_day == time_of_day;
}

float TimeSystem::get_time_percentage_until(const TimeOfDay until_time_of_day) const {
    const float tp = get_time_percentage();
    const auto current_idx = static_cast<size_t>(Game::get_instance()->world.time_of_day);
    const auto& current_range = TIME_OF_DAY_INTERVALS[current_idx];
    const auto& next_range = TIME_OF_DAY_INTERVALS[static_cast<size_t>(until_time_of_day)];

    const float start = current_range.first;
    const float end = next_range.first;

    float t;
    if (start < end) {
        t = (tp - start) / (end - start);
    } else {
        // Wrapping case
        const float duration = (1.0f - start) + end;
        const float progress = (tp >= start) ? (tp - start) : (1.0f - start + tp);
        t = progress / duration;
    }

    return std::clamp(t, 0.0f, 1.0f);
}

glm::vec4 TimeSystem::get_ambient_colour() const {
    const float tp = get_time_percentage();
    for (size_t i = 0; i < AMBIENT_INTERVAL_COUNT; ++i) {
        const size_t next_i = (i + 1) % AMBIENT_INTERVAL_COUNT;
        const float segment_span = wrap_cycle_distance(AMBIENT_CENTRES[i], AMBIENT_CENTRES[next_i]);
        const float segment_progress = wrap_cycle_distance(AMBIENT_CENTRES[i], tp);

        if (segment_progress <= segment_span) {
            const float t = (segment_span > 0.0f) ? (segment_progress / segment_span) : 0.0f;
            const float smooth_t = t * t * (3.0f - 2.0f * t);
            return glm::mix(AMBIENT_COLOURS[i], AMBIENT_COLOURS[next_i], smooth_t);
        }
    }

    return NIGHT_COLOUR;
}

std::string TimeSystem::get_system_name() {
    return "TimeSystem";
}
