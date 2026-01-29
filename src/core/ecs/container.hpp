#pragma once

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <unordered_map>
#include <vector>

#include "core/singleton.hpp"
#include "entity.hpp"

// Common interface to refer to all containers in the ECS registry
struct ContainerInterface {
    virtual void clear() = 0;
    virtual std::size_t size() = 0;
    virtual void remove(Entity e) = 0;
    virtual bool has(Entity entity) = 0;
};

// A container that stores components of type 'Component' and associated
// entities
template <typename Component>  // A component can be any class
class ComponentContainer : public ContainerInterface,
                           public Singleton<ComponentContainer<Component>> {
    friend class Singleton<ComponentContainer<Component>>;

    // The hash map from Entity -> array index.
    std::unordered_map<unsigned int, unsigned int> map_entity_componentID;
    std::vector<Component> components;
    std::vector<Entity> entities;

public:
    // Inserting a component c associated to entity e
    Component& insert(Entity e, Component c);

    // The emplace function takes the the provided arguments Args, creates a new
    // object of type Component, and inserts it into the ECS system
    template <typename... Args>
    Component& emplace(Entity e, Args&&... args);

    template <typename... Args>
    Component& emplace_with_duplicates(Entity e, Args&&... args);

    // A wrapper to return the component of an entity
    Component& get(Entity e);

    // Check if entity has a component of type 'Component'
    bool has(Entity entity) override;

    // Remove an component and pack the container to re-use the empty space
    void remove(Entity e) override;

    // Remove all components of type 'Component'
    void clear() override;

    // Report the number of components of type 'Component'
    size_t size() override;

    // Sort the components and associated entity assignment structures by the
    // comparisonFunction, see std::sort
    template <class Compare>
    void sort(Compare comparisonFunction);
};

// Implementation of ComponentContainer template methods
template <typename Component>
Component& ComponentContainer<Component>::insert(Entity e, Component c) {
    // Usually, every entity should only have one instance of each component
    // type
    assert(!has(e) && "Entity already contained in ECS registry");

    map_entity_componentID[e] = (unsigned int)components.size();
    components.push_back(std::move(c));
    entities.push_back(e);
    return components.back();
}

template <typename Component>
template <typename... Args>
Component& ComponentContainer<Component>::emplace(Entity e, Args&&... args) {
    return insert(e, Component(std::forward<Args>(args)...));
}

template <typename Component>
template <typename... Args>
Component& ComponentContainer<Component>::emplace_with_duplicates(
    Entity e, Args&&... args) {
    return insert(e, Component(std::forward<Args>(args)...), false);
}

template <typename Component>
Component& ComponentContainer<Component>::get(Entity e) {
    assert(has(e) && "Entity not contained in ECS registry");
    return components[map_entity_componentID[e]];
}

template <typename Component>
bool ComponentContainer<Component>::has(Entity entity) {
    return map_entity_componentID.count(entity) > 0;
}

template <typename Component>
void ComponentContainer<Component>::remove(Entity e) {
    if (has(e)) {
        // Get the current position
        int cID = map_entity_componentID[e];

        // Move the last element to position cID using the move operator
        components[cID] = std::move(components.back());
        entities[cID] = entities.back();
        map_entity_componentID[entities.back()] = cID;

        // Erase the old component and free its memory
        map_entity_componentID.erase(e);
        components.pop_back();
        entities.pop_back();
    }
}

template <typename Component>
void ComponentContainer<Component>::clear() {
    map_entity_componentID.clear();
    components.clear();
    entities.clear();
}

template <typename Component>
std::size_t ComponentContainer<Component>::size() {
    return components.size();
}

template <typename Component>
template <class Compare>
void ComponentContainer<Component>::sort(Compare comparisonFunction) {
    std::sort(entities.begin(), entities.end(), comparisonFunction);
    std::vector<Component> components_new;
    components_new.reserve(components.size());
    std::transform(entities.begin(), entities.end(),
                   std::back_inserter(components_new),
                   [&](Entity e) { return std::move(get(e)); });
    components = std::move(components_new);
    for (unsigned int i = 0; i < entities.size(); i++) {
        map_entity_componentID[entities[i]] = i;
    }
}