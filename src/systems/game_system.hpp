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
 *
 */
template <class T>
class GameSystem : public BaseSystem, public Singleton<T> {
protected:
    Logger logger;
    virtual ~GameSystem() override = default;

public:
    void initialize(int a_priority) {
        BaseSystem* instance =
            static_cast<BaseSystem*>(Singleton<T>::get_instance());
        WorldSystem::get_instance()->register_system(instance);
        BaseSystem::initialize(a_priority);
    }

    virtual void step(float dt) override {
        assert(false && "GameSystem is an abstract class and cannot step");
    }

    std::string get_system_name() override {
        return typeid(*this).name();
    }
};
