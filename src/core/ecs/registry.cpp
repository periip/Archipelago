#include "registry.hpp"

ECSRegistry registry;

void ECSRegistry::clear_all_components() {
    for (ContainerInterface* reg : registry_list) {
        reg->clear();
    }
}

void ECSRegistry::list_all_components() {
    printf("Debug info on all registry entries:\n");
    for (ContainerInterface* reg : registry_list) {
        if (reg->size() > 0) {
            printf("%4d components of type %s\n", static_cast<int>(reg->size()), typeid(*reg).name());
        }
    }
}

void ECSRegistry::list_all_components_of(Entity e) {
    printf("Debug info on components of entity %u:\n", e.id());
    for (ContainerInterface* reg : registry_list) {
        if (reg->has(e)) {
            printf("type %s\n", typeid(*reg).name());
        }
    }
}

void ECSRegistry::remove_all_components_of(Entity e) {
    logger.debug("Removing all components for entity %d...", e.id());
    if (transforms.has(e)) {
        const auto& self_transform = transforms.get(e);
        if (self_transform.parent.id() > 0) {
            // If this entity has a parent, we need to remove the reference from the parent to avoid dangling
            // reference
            if (registry.transforms.has(self_transform.parent)) {
                auto& parent_transform = transforms.get(self_transform.parent);
                auto& siblings = parent_transform.children;
                siblings.erase(std::find(siblings.begin(), siblings.end(), e));
            }
        }
        // Requires recursive cleaning
        std::stack<std::pair<Entity, Transform&>> stk;
        stk.emplace(e, transforms.get(e));
        while (!stk.empty()) {
            auto [entity, transform] = stk.top();
            if (transform.children.empty()) {
                for (ContainerInterface* reg : registry_list) {
                    reg->remove(entity);
                }
                stk.pop();
            } else {
                auto next = transform.children.back();
                stk.emplace(next, transforms.get(next));
                transform.children.pop_back();
            }
        }
        return;
    }

    // No transform case: just simply remove them...
    for (ContainerInterface* reg : registry_list) {
        reg->remove(e);
    }
}

std::vector<ContainerInterface*> ECSRegistry::get_all_components() {
    return registry_list;
}
