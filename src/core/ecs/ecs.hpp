#pragma once

#include <algorithm>
#include <cassert>
#include <iterator>
#include <nlohmann/json.hpp>
#include <optional>
#include <unordered_map>
#include <utility>
#include <vector>

#include "core/logger.hpp"
#include "entity.hpp"

// SFINAE Helper to check if a type is serializable to json
template <typename T, typename = void>
struct is_serializable : std::false_type {};

template <typename T>
struct is_serializable<T, std::void_t<decltype(nlohmann::json(std::declval<T>()))>> : std::true_type {};

template <class T>
using reference_optional = std::optional<std::reference_wrapper<T>>;

struct EmptyStruct {};

// Common interface to refer to all containers in the ECS registry
struct ContainerInterface {
    bool serializes = true;
    virtual ~ContainerInterface() = default;
    virtual void clear() = 0;
    virtual size_t size() = 0;
    virtual void remove(Entity e) = 0;
    virtual bool has(Entity entity) = 0;
    virtual nlohmann::json serialize(Entity e) = 0;
    virtual void deserialize(Entity e, const nlohmann::json& j) = 0;
    virtual const char* get_component_name() = 0;
    virtual size_t component_size() = 0;
};

struct ECSHashNode {
    unsigned int id = 0;
    unsigned int component_id = 0;
};

class ECSHashMap {
    const static unsigned char BUCKET_SIZE = 4;
    unsigned int alloc_size;
    std::vector<std::array<ECSHashNode, BUCKET_SIZE>> id_to_components;
    unsigned int hash_func(unsigned int id);
    void rehash();

public:
    ECSHashMap();

    bool count(unsigned int id);
    void erase(unsigned int id);
    void clear();

    unsigned int& operator[](unsigned int id) {
        assert(id != 0 && "Entity ID equal to 0 not allowed");

        auto hash_val = hash_func(id);
        for (auto i = 0; i < BUCKET_SIZE; i++) {
            if (id_to_components[hash_val][i].id == id) {
                return id_to_components[hash_val][i].component_id;
            }
        }

        while (id_to_components[hash_val].back().id != 0) {
            rehash();
            hash_val = hash_func(id);
        }

        for (auto i = 0; i < BUCKET_SIZE; i++) {
            if (id_to_components[hash_val][i].id == 0) {
                id_to_components[hash_val][i].id = id;
                return id_to_components[hash_val][i].component_id;
            }
        }

        assert(false && "Cannot allocate space for new ID");
    }
};

// A container that stores components of type 'Component' and associated
// entities
template <typename Component>  // A component can be any class
class ComponentContainer : public ContainerInterface {
private:
    // The hash map from Entity -> array index.
    ECSHashMap map_entity_componentID;  // the entity is cast to uint to be hashable.
    bool registered = false;
    Logger logger;
    const char* m_name;

public:
    // Container of all components of type 'Component'
    std::vector<Component> components;

    // The corresponding entities
    std::vector<Entity> entities;

    // Constructor that registers the type
    explicit ComponentContainer(const char* name, bool a_serializes = true) : m_name(name) {
        logger = Logger("ComponentContainer", LoggerCategory::Core);
        serializes = a_serializes;
    }

    inline Component& upsert(const Entity& e, const Component& c) {
        if (has(e)) {
            int id = map_entity_componentID[e];
            components[id] = c;
            return components[id];
        }
        return insert(e, c);
    }

    // Inserting a component c associated to entity e
    inline Component& insert(Entity e, Component c, bool check_for_duplicates = true) {
        // Usually, every entity should only have one instance of each component
        // type
        assert(!(check_for_duplicates && has(e)) && "Entity already contained in ECS registry");

        map_entity_componentID[e] = static_cast<unsigned int>(components.size());
        components.push_back(std::move(c));  // the move enforces move instead of copy constructor
        entities.push_back(e);
        return components.back();
    };

    // The emplace function takes the the provided arguments Args, creates a new
    // object of type Component, and inserts it into the ECS system
    template <typename... Args>
    Component& emplace(Entity e, Args&&... args) {
        return insert(e, Component(std::forward<Args>(args)...));
    };

    template <typename... Args>
    Component& emplace_with_duplicates(Entity e, Args&&... args) {
        return insert(e, Component(std::forward<Args>(args)...), false);
    };

    template <typename... Args>
    Component& get_or_emplace(Entity e, Args&&... args) {
        if (!has(e)) {
            insert(e, Component(std::forward<Args>(args)...));
        }
        return get(e);
    }

    // A wrapper to return the component of an entity
    Component& get(Entity e) {
        assert(has(e) && "Entity not contained in ECS registry");
        return components[map_entity_componentID[e]];
    }

    reference_optional<Component> get_optional(Entity e) {
        return has(e) ? std::make_optional<std::reference_wrapper<Component>>(
                            std::ref(components[map_entity_componentID[e]]))
                      : std::nullopt;
    }

    reference_optional<const Component> get_const_optional(Entity e) {
        return has(e) ? std::make_optional<std::reference_wrapper<const Component>>(
                            std::cref(components[map_entity_componentID[e]]))
                      : std::nullopt;
    }

    // Check if entity has a component of type 'Component'
    bool has(Entity entity) override {
        return map_entity_componentID.count(entity) > 0;
    }

    // Remove an component and pack the container to re-use the empty space
    void remove(Entity e) override {
        if (has(e)) {
            // Get the current position
            int cID = map_entity_componentID[e];

            // Move the last element to position cID using the move operator
            // Note, components[cID] = components.back() would trigger the copy
            // instead of move operator
            components[cID] = std::move(components.back());
            entities[cID] = entities.back();  // the entity is only a single index, copy it.
            map_entity_componentID[entities.back()] = cID;

            // Erase the old component and free its memory
            map_entity_componentID.erase(e);
            components.pop_back();
            entities.pop_back();
            // Note, one could mark the id for re-use
        }
    };

    // Remove all components of type 'Component'
    void clear() override {
        map_entity_componentID.clear();
        components.clear();
        entities.clear();
    }

    // Report the number of components of type 'Component'
    size_t size() override {
        return components.size();
    }

    size_t component_size() override {
        return sizeof(Component);
    }

    nlohmann::json serialize(Entity e) override {
        if (!serializes) {
            return nullptr;
        }
        if (!has(e)) {
            return nullptr;
        }
        if (sizeof(Component) == sizeof(EmptyStruct)) {
            // If the struct is empty, we will just serialize its existence as true
            return true;
        }
        if constexpr (is_serializable<Component>::value) {
            return get(e);
        }
        return nullptr;
    }

    void deserialize(Entity e, const nlohmann::json& j) override {
        if (sizeof(Component) == sizeof(EmptyStruct)) {
            emplace(e);
            return;
        }

        if constexpr (is_serializable<Component>::value) {
            if (!j.is_null()) {
                try {
                    insert(e, j.template get<Component>());
                } catch (const std::exception& exc) {
                    logger.fatal("Failed to deserialize component %s for entity %u: %s", m_name, e.id(), exc.what());
                    assert(false);
                }
            }
        }
    }

    const char* get_component_name() override {
        return m_name;
    }

    // Iterate over entity-component pairs in lockstep.
    template <typename Callback>
    void for_each(Callback&& callback) {
        for (size_t i = 0; i < components.size(); ++i) {
            callback(entities[i], components[i]);
        }
    }

    template <typename Callback>
    void for_each(Callback&& callback) const {
        for (size_t i = 0; i < components.size(); ++i) {
            callback(entities[i], components[i]);
        }
    }

    // Sort the components and associated entity assignment structures by the
    // comparisonFunction, see std::sort
    template <class Compare>
    void sort(Compare comparisonFunction) {
        // First sort the entity list as desired
        std::sort(entities.begin(), entities.end(), comparisonFunction);
        // Now re-arrange the components (Note, creates a new vector, which may
        // be slow! Not sure if in-place could be faster:
        // https://stackoverflow.com/questions/63703637/how-to-efficiently-permute-an-array-in-place-using-stdswap)
        std::vector<Component> components_new;
        components_new.reserve(components.size());
        std::transform(entities.begin(), entities.end(), std::back_inserter(components_new), [&](Entity e) {
            return std::move(get(e));
        });                                      // note, the get still uses the old hash map (on purpose!)
        components = std::move(components_new);  // note, we use move operations to not create
                                                 // unneccesary copies of objects, but memory is
                                                 // still allocated for the new vector
        // Fill the new hashmap
        for (unsigned int i = 0; i < entities.size(); i++) {
            map_entity_componentID[entities[i]] = i;
        }
    }
};

#include "serialization.hpp"
