#pragma once
#include <vector>

#include "components.hpp"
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
    ComponentContainer<Tile> tiles;
    ComponentContainer<Tree> trees;
    ComponentContainer<Creature> creatures;
    ComponentContainer<Player> players;
    ComponentContainer<Mesh*> meshPtrs;
    ComponentContainer<Deadly> deadlys;
    ComponentContainer<Interactable> interactables;
    ComponentContainer<Placeable> placeables;
    ComponentContainer<vec3> colors;
    ComponentContainer<Motion> motions;
    ComponentContainer<Collision> collisions;
    ComponentContainer<DebugComponent> debugComponents;
    ComponentContainer<Projectile> projectiles;
    ComponentContainer<Item> items;
    ComponentContainer<Eatable> eatables;
    ComponentContainer<Texture> textures;
    ComponentContainer<Tween> tweens;
    ComponentContainer<Inventory> inventories;

    // collision/physics
    ComponentContainer<CollisionFilter> collision_filters;
    ComponentContainer<WorldRegion> world_regions;
    ComponentContainer<BoundingBox> bounding_boxes;
    ComponentContainer<WorldObject> world_objects;
    ComponentContainer<Movement> movings;
    ComponentContainer<Inventory> inventories;

    // Prevent copying of ECSRegistry to prevent dangling pointers
    ECSRegistry(const ECSRegistry&) = delete;
    ECSRegistry& operator=(const ECSRegistry&) = delete;

    // constructor that adds all containers for looping over them
    ECSRegistry() {
        logger = Logger("ECS", LoggerCategory::Core);
        registry_list.push_back(&tiles);
        registry_list.push_back(&trees);
        registry_list.push_back(&creatures);
        registry_list.push_back(&players);
        registry_list.push_back(&meshPtrs);
        registry_list.push_back(&deadlys);
        registry_list.push_back(&interactables);
        registry_list.push_back(&placeables);
        registry_list.push_back(&colors);
        registry_list.push_back(&motions);
        registry_list.push_back(&collisions);
        registry_list.push_back(&debugComponents);
        registry_list.push_back(&projectiles);
        registry_list.push_back(&items);
        registry_list.push_back(&eatables);
        registry_list.push_back(&textures);
        registry_list.push_back(&tweens);
        registry_list.push_back(&inventories);

        // colliion/physics related
        registry_list.push_back(&collision_filters);
        registry_list.push_back(&world_regions);
        registry_list.push_back(&bounding_boxes);
        registry_list.push_back(&world_objects);
        registry_list.push_back(&movings);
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
                printf("%4d components of type %s\n", (int)reg->size(),
                       typeid(*reg).name());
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
        logger.info(format("Removing all components for entity %d...", e.id()));
        for (ContainerInterface* reg : registry_list) {
            if (reg != nullptr) {
                reg->remove(e);
            }
        }
    }
};

extern ECSRegistry registry;
