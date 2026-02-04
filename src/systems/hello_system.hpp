#include "core/ecs/components.hpp"
#include "core/logger.hpp"
#include "systems/game_system.hpp"

/**
 * @brief A system for saying hello periodically to the console.
 * Demonstrates how the GameSystem class is used.
 */
class HelloSystem : public GameSystem<HelloSystem> {
    int priority;
    float timer;
    float interval;

public:
    /**
     * @brief Initialize the Hello System
     *
     * @param a_priority The priority of the system. The higher the priority the
     * sooner it gets executed first.
     * @param a_interval The interval in milliseconds between each hello
     * message.
     */
    void initialize(int a_priority, float a_interval);
    /**
     * @brief Says hello every interval milliseconds
     *
     * @param dt
     */
    void step(float dt) override;

    void createPlayer();
};
