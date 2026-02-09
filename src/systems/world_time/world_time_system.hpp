#include "core/logger.hpp"
#include "core/randomizer.hpp"
#include "core/world_time/world_time.hpp"
#include "systems/game_system.hpp"

class WorldTimeSystem : public GameSystem<WorldTimeSystem> {
    friend class GameSystem<WorldTimeSystem>;

public:
    WorldTime world;
    static Logger logger;

    // starts a new day
    void initialize(int a_priority) override;

    // updates day time and calls newDay() when required and updates tides
    void step(float step) override;

    // called when a new day starts, chooses random weather for the day
    void newDay();

    // updates tide depending on time of day
    void updateTides(float elapsed_ms);

    // HELPERS
    void randomizeWeather();

    float get_time_percentage();
};
