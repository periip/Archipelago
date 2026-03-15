#pragma once
#include <stack>
#include <vector>

#include "components.hpp"
#include "core/ecs/ecs.hpp"
#include "core/format.hpp"
#include "core/logger.hpp"
#include "ecs.hpp"
#include "render/texture.hpp"

class ECSRegistry {
    // callbacks to remove a particular or all entities in the system
    std::vector<ContainerInterface*> registry_list;
    Logger logger;

public:
    // created list of all components this game has
    ComponentContainer<Creature> creatures;
    ComponentContainer<Deadly> deadlys;
    ComponentContainer<Health> healths;
    ComponentContainer<Lifespan> lifespans;
    ComponentContainer<Interactable> interactables;
    ComponentContainer<vec3> colors;
    ComponentContainer<Transform> transforms;
    ComponentContainer<Motion> motions;
    ComponentContainer<Collision> collisions;
    ComponentContainer<Proximity> proximities;
    ComponentContainer<Nearby> nearbys;
    ComponentContainer<Item> items;
    ComponentContainer<Sprite> sprites;
    ComponentContainer<Tween> tweens;
    ComponentContainer<Inventory> inventories;
    ComponentContainer<Notification> notifications;
    ComponentContainer<Nearest> nearests;
    ComponentContainer<Animate> animates;
    ComponentContainer<Outline> outlines;
    ComponentContainer<DebugMesh> debug_meshes;
    ComponentContainer<Interacted> interacteds;
    ComponentContainer<MusicMemoryController> music_memory_controllers;
    ComponentContainer<MusicMemoryBlock> music_memory_blocks;
    ComponentContainer<Hint> hints;
    ComponentContainer<DeathTween> death_tweens;
    ComponentContainer<Footstep> footsteps;
    ComponentContainer<ModelMatrix> model_matrices;
    ComponentContainer<Collider> colliders;

    ComponentContainer<Unstoppable> unstoppables;

    ComponentContainer<TideTile> tide_tiles;

    // Prevent copying of ECSRegistry to prevent dangling pointers
    ECSRegistry(const ECSRegistry&) = delete;
    ECSRegistry& operator=(const ECSRegistry&) = delete;

    // constructor that adds all containers for looping over them
    ECSRegistry() {
        logger = Logger("ECS", LoggerCategory::Core);
        registry_list.push_back(&creatures);
        registry_list.push_back(&deadlys);
        registry_list.push_back(&healths);
        registry_list.push_back(&lifespans);
        registry_list.push_back(&interactables);
        registry_list.push_back(&colors);
        registry_list.push_back(&transforms);
        registry_list.push_back(&motions);
        registry_list.push_back(&collisions);
        registry_list.push_back(&proximities);
        registry_list.push_back(&nearbys);
        registry_list.push_back(&items);
        registry_list.push_back(&sprites);
        registry_list.push_back(&tweens);
        registry_list.push_back(&inventories);
        registry_list.push_back(&notifications);
        registry_list.push_back(&nearests);
        registry_list.push_back(&animates);
        registry_list.push_back(&outlines);
        registry_list.push_back(&interacteds);
        registry_list.push_back(&music_memory_controllers);
        registry_list.push_back(&music_memory_blocks);
        registry_list.push_back(&hints);
        registry_list.push_back(&debug_meshes);
        registry_list.push_back(&death_tweens);
        registry_list.push_back(&footsteps);
        registry_list.push_back(&model_matrices);
        registry_list.push_back(&colliders);

        registry_list.push_back(&unstoppables);
        registry_list.push_back(&tide_tiles);
    }

    void clear_all_components() {
        for (ContainerInterface* reg : registry_list) {
            reg->clear();
        }
    }

    void list_all_components() {
        printf("Debug info on all registry entries:\n");
        for (ContainerInterface* reg : registry_list) {
            if (reg->size() > 0) {
                printf("%4d components of type %s\n", (int)reg->size(), typeid(*reg).name());
            }
        }
    }

    void list_all_components_of(Entity e) {
        printf("Debug info on components of entity %u:\n", (unsigned int)e);
        for (ContainerInterface* reg : registry_list) {
            if (reg->has(e)) {
                printf("type %s\n", typeid(*reg).name());
            }
        }
    }

    void remove_all_components_of(Entity e) {
        logger.debug("Removing all components for entity %d...", e.id());
        if (transforms.has(e)) {
            const auto& self_transform = transforms.get(e);
            if (self_transform.parent.id() > 0) {
                // If this entity has a parent, we need to remove the reference from the parent to avoid dangling
                // reference
                auto& parent_transform = transforms.get(self_transform.parent);
                auto& siblings = parent_transform.children;
                siblings.erase(std::find(siblings.begin(), siblings.end(), e));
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
};

extern ECSRegistry registry;
