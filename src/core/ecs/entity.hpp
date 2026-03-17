#pragma once

#include <functional>

// Unique identifier for all entities
class Entity {
    unsigned int m_id;
    static unsigned int id_count;  // defaults to 0 (invalid), need to init 1

public:
    Entity() {
        // ensure that each entity gets a unique ID
        m_id = id_count++;  // assign and increment
    }

    Entity(unsigned int id) {
        m_id = id;
    }

    ~Entity() = default;

    operator unsigned int() const {
        return m_id;
    }  // enables automatic casting to int

    unsigned int id() const {
        return m_id;
    }

    static unsigned int get_id_count() {
        return id_count;
    }

    static void set_id_count(const unsigned int count) {
        id_count = count;
    }

    operator bool() const {
        return m_id > 0;
    }

    friend bool operator!(const Entity& e) {
        return e.id() == 0;
    }

    friend bool operator==(const Entity& a, const Entity& b) {
        return a.id() == b.id();
    }

    friend bool operator<(const Entity& a, const Entity& b) {
        return a.id() < b.id();
    }
};

namespace std {
template <>
struct hash<Entity> {
    std::size_t operator()(const Entity& entity) const noexcept {
        return std::hash<unsigned int>{}(entity.id());
    }
};
}  // namespace std
