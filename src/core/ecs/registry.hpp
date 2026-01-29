#pragma once
#include <unordered_set>

#include "components.hpp"
#include "container.hpp"
#include "core/logger.hpp"
#include "core/singleton.hpp"
#include "entity.hpp"

class Registry : public Singleton<Registry> {
    friend class Singleton<Registry>;
    std::unordered_set<ContainerInterface*> registry_list;

    static Logger logger;

    void try_register_component_type(ContainerInterface* container);

public:
    template <class T>
    T& get(Entity e);
    template <class T>
    void insert(Entity e, T c);
    void clear_all_components();
    void list_all_components();
    void list_all_components_of(Entity e);
    void remove_all_components_of(Entity e);
};

template <class T>
T& Registry::get(Entity e) {
    auto container = ComponentContainer<T>::get_instance();
    try_register_component_type(static_cast<ContainerInterface*>(container));
    return container->get(e);
}

template <class T>
void Registry::insert(Entity e, T c) {
    ComponentContainer<T>::get_instance()->insert(e, c);
}
