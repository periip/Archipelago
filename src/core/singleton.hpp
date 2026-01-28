#pragma once

/**
 * @brief A Singleton pattern class for systems and utilities.
 * Should treat it as an interface.
 * Reference from https://refactoring.guru/design-patterns/singleton/cpp/example
 * and https://en.wikipedia.org/wiki/Singleton_pattern
 * and
 * https://laristra.github.io/flecsi/src/developer-guide/patterns/meyers_singleton.html
 */
template <typename T>
class Singleton {
protected:
    Singleton() = default;
    virtual ~Singleton() = default;

public:
    Singleton(Singleton& other) = delete;
    void operator=(const Singleton&) = delete;
    static T* get_instance();
};

template <typename T>
T* Singleton<T>::get_instance() {
    static T instance;
    return &instance;
}
