#pragma once

#include <cassert>

/**
 * @brief Abstract base class for generic systems.
 * Virtual functions are needed as per
 * https://stackoverflow.com/questions/2391679/why-do-we-need-virtual-functions-in-c
 */
class BaseSystem {
protected:
    bool enabled = true;
    int priority = 0;

public:
    virtual bool is_enabled() {
        return enabled;
    }

    virtual void enable() {
        enabled = true;
    }

    virtual void disable() {
        enabled = false;
    }

    virtual int get_priority() const {
        return priority;
    }

    virtual void initialize(int a_priority) {
        priority = a_priority;
    }

    virtual void step(float dt) {
        assert(false && "BaseSystem is an abstract class and cannot step");
    }
};
