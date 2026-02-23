#pragma once

#include <cassert>
#include <typeinfo>

#include "core/base_system.hpp"
#include "core/logger.hpp"
#include "core/singleton.hpp"
#include "systems/world_system.hpp"

/**
 * @brief Game system class for all systems in the engine.
 * Automatically registers itself to the WorldSystem upon initialization.
 */
template <class T>
class GameSystem : public BaseSystem, public Singleton<T> {
    friend class Singleton<T>;

protected:
    Logger logger;
    ~GameSystem() override = default;

public:
    /**
     * @brief Initialize the Game System and register it to the World System.
     *
     * @param a_priority The priority of the system. The higher the priority the
     * sooner it gets executed first.
     */
    void initialize(int a_priority) override {
        initialize(a_priority, LoggerCategory::System);
    }

    void initialize(int a_priority, LoggerCategory logger_category) {
        const std::string system_name = get_system_name();
        logger = Logger(system_name, logger_category);

        // Call initialize first to initialize the priority
        BaseSystem::initialize(a_priority);
        auto instance = static_cast<BaseSystem*>(GameSystem<T>::get_instance());
        WorldSystem::get_instance()->register_system(instance);

        logger.info("Successfully initialized %s with priority %d", system_name.c_str(), a_priority);
    }

    void step([[maybe_unused]] float dt) override {
        assert(false && "GameSystem is an abstract class and cannot step");
    }

    /**
     * @brief Get the system name object
     *
     * @return std::string
     */
    std::string get_system_name() override {
        return typeid(*this).name();
    }
};
