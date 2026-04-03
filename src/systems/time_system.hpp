#pragma once

#include "core/world_time.hpp"
#include "systems/game_system.hpp"

class TimeSystem : public GameSystem<TimeSystem> {
    friend class GameSystem<TimeSystem>;

public:
    void initialize(int a_priority) override;
    void step(float step) override;
    std::string get_system_name() override;

    /**
     * Called when a new day starts, chooses random weather for the day
     */
    void new_day();

    /**
     * Updates tide depending on time of day
     * @param elapsed_ms elapsed time this tick
     */
    void update_tides(float elapsed_ms);

    /**
     * Get the current time of day as a percent
     * @return 0.0 if the day has just started and approaching 1.00 if it has just ended
     */
    float get_time_percentage() const;

    bool is_time_of_day(const TimeOfDay time_of_day) const;

    std::string tide_to_string() const;

    glm::vec4 get_ambient_colour() const;

private:
    // Music state tracking
    std::string m_current_track;

    void update_music();
    void randomize_weather();
    void update_time_of_day();
    float get_time_percentage_until(const TimeOfDay until_time_of_day) const;
};
