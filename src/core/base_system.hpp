#pragma once

#include <cassert>
#include <string>

/**
 * @brief Abstract base class for generic systems.
 * Virtual functions are needed as per
 * https://stackoverflow.com/questions/2391679/why-do-we-need-virtual-functions-in-c
 */
class BaseSystem {
protected:
    bool enabled = true;
    bool paused = true;
    int priority = 0;

public:
    bool is_enabled() {
        return enabled;
    }

    void enable() {
        enabled = true;
    }

    void disable() {
        enabled = false;
    }

    int get_priority() const {
        return priority;
    }

    virtual void initialize(int a_priority) {
        priority = a_priority;
    }

    void set_paused(bool _paused) {
        paused = _paused;
    }

    bool is_paused() {
        return paused;
    }

    virtual void reset() {}

    virtual void step(float dt) = 0;
    virtual std::string get_system_name() = 0;
};
