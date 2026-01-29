#include "registry.hpp"

#include <algorithm>
#include <typeinfo>

#include "core/format.hpp"
#include "core/logger.hpp"

Logger Registry::logger("ECS");

void Registry::try_register_component_type(ContainerInterface* container) {
    if (registry_list.find(container) == registry_list.end()) {
        registry_list.insert(container);
    }
}

void Registry::clear_all_components() {
    for (ContainerInterface* reg : registry_list) {
        reg->clear();
    }
}

void Registry::list_all_components() {
    logger.debug("Debug info on all registry entries:\n");
    for (ContainerInterface* reg : registry_list) {
        if (reg->size() > 0) {
            logger.debug(format("%4d components of type %s\n", (int)reg->size(),
                                typeid(*reg).name()));
        }
    }
}

void Registry::list_all_components_of(Entity e) {
    logger.debug(
        format("Debug info on components of entity %u:\n", (unsigned int)e));
    for (ContainerInterface* reg : registry_list) {
        if (reg->has(e)) {
            logger.debug(format("type %s\n", typeid(*reg).name()));
        }
    }
}

void Registry::remove_all_components_of(Entity e) {
    for (ContainerInterface* reg : registry_list) {
        reg->remove(e);
    }
}