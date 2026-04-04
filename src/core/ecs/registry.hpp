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
    ComponentContainer<Creature> creatures{"creatures"};
    ComponentContainer<Deadly> deadlys{"deadlys"};
    ComponentContainer<PlayerAttacked> player_attackeds{"player_attackeds"};
    ComponentContainer<Health> healths{"healths"};
    ComponentContainer<Vitals> vitals{"vitals"};
    ComponentContainer<Lifespan> lifespans{"lifespans"};
    ComponentContainer<Interactable> interactables{"interactables"};
    ComponentContainer<vec3> colors{"colors"};
    ComponentContainer<Transform> transforms{"transforms"};
    ComponentContainer<Motion> motions{"motions"};
    ComponentContainer<Collision> collisions{"collisions"};
    ComponentContainer<Proximity> proximities{"proximities"};
    ComponentContainer<Nearby> nearbys{"nearbys", false};
    ComponentContainer<Item> items{"items"};
    ComponentContainer<Sprite> sprites{"sprites"};
    ComponentContainer<Tween> tweens{"tweens", false};
    ComponentContainer<Inventory> inventories{"inventories"};
    ComponentContainer<Notification> notifications{"notifications", false};
    ComponentContainer<Nearest> nearests{"nearests", false};
    ComponentContainer<Animate> animates{"animates"};
    ComponentContainer<Outline> outlines{"outlines"};
    ComponentContainer<DebugMesh> debug_meshes{"debug_meshes"};
    ComponentContainer<Interacted> interacteds{"interacteds"};
    ComponentContainer<ObjectiveTarget> objective_targets{"objective_targets"};

    ComponentContainer<MusicMemoryController> music_memory_controllers{"music_memory_controllers"};
    ComponentContainer<MusicMemoryBlock> music_memory_blocks{"music_memory_blocks"};
    ComponentContainer<MoonPuzzleController> moon_puzzle_controllers{"moon_puzzle_controllers"};
    ComponentContainer<MoonPuzzleBlock> moon_puzzle_blocks{"moon_puzzle_blocks"};
    ComponentContainer<MazeController> maze_controllers{"maze_controllers"};
    ComponentContainer<MazeBlock> maze_blocks{"maze_blocks"};
    ComponentContainer<FlashlightController> flashlight_controllers{"flashlight_controllers"};
    ComponentContainer<FlashlightBlock> flashlight_blocks{"flashlight_blocks"};
    ComponentContainer<FinishedPuzzle> finished_puzzles{"finished_puzzles"};

    ComponentContainer<Hint> hints{"hints", false};
    ComponentContainer<DeathTween> death_tweens{"death_tweens"};
    ComponentContainer<Footstep> footsteps{"footsteps"};
    ComponentContainer<StaticTransform> static_transforms{"static_transforms"};
    ComponentContainer<Collider> colliders{"colliders"};
    ComponentContainer<Saveable> saveables{"saveables"};
    ComponentContainer<Text> texts{"texts"};
    ComponentContainer<Particle> particles{"particles"};
    ComponentContainer<ParticleGeneratorGroup> particle_generator_groups{"particle_generator_groups"};
    ComponentContainer<LootTable> loot_tables{"loot_tables"};
    ComponentContainer<NoteItem> note_items{"note_items"};
    ComponentContainer<CutsceneEntity> cutscene_entities{"cutscene_entities", false};
    ComponentContainer<ResourceNode> resource_nodes{"resource_nodes"};
    ComponentContainer<GroundNode> ground_nodes{"ground_nodes"};
    ComponentContainer<Decoration> decorations{"decorations"};
    ComponentContainer<Repairable> repairables{"repairables"};
    ComponentContainer<MapSortable> map_sortables{"map_sortables"};

    ComponentContainer<RepairableTile> repairable_tiles{"repairable_tiles"};
    ComponentContainer<NPC> npcs{"npcs"};

    ComponentContainer<RepairableStruct> repairable_structures{"repairable_structures"};
    ComponentContainer<Maze> mazes{"mazes"};
    ComponentContainer<Chest> chests{"chests"};
    ComponentContainer<Reusable> reusables{"reusables"};
    ComponentContainer<WaterSource> water_sources{"water_sources"};
    

    ComponentContainer<IFrame> iframes{"iframes"};

    // Prevent copying of ECSRegistry to prevent dangling pointers
    ECSRegistry(const ECSRegistry&) = delete;
    ECSRegistry& operator=(const ECSRegistry&) = delete;

    // constructor that adds all containers for looping over them
    ECSRegistry() {
        logger = Logger("ECS", LoggerCategory::Core);
        registry_list.push_back(&creatures);
        registry_list.push_back(&deadlys);
        registry_list.push_back(&player_attackeds);
        registry_list.push_back(&healths);
        registry_list.push_back(&vitals);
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
        registry_list.push_back(&objective_targets);

        registry_list.push_back(&music_memory_controllers);
        registry_list.push_back(&music_memory_blocks);
        registry_list.push_back(&moon_puzzle_controllers);
        registry_list.push_back(&moon_puzzle_blocks);
        registry_list.push_back(&maze_controllers);
        registry_list.push_back(&maze_blocks);
        registry_list.push_back(&flashlight_controllers);
        registry_list.push_back(&flashlight_blocks);
        registry_list.push_back(&finished_puzzles);

        registry_list.push_back(&hints);
        registry_list.push_back(&debug_meshes);
        registry_list.push_back(&death_tweens);
        registry_list.push_back(&footsteps);
        registry_list.push_back(&static_transforms);
        registry_list.push_back(&colliders);
        registry_list.push_back(&texts);
        registry_list.push_back(&saveables);
        registry_list.push_back(&particles);
        registry_list.push_back(&particle_generator_groups);
        registry_list.push_back(&loot_tables);
        registry_list.push_back(&note_items);
        registry_list.push_back(&cutscene_entities);
        registry_list.push_back(&resource_nodes);
        registry_list.push_back(&ground_nodes);
        registry_list.push_back(&decorations);
        registry_list.push_back(&repairables);
        registry_list.push_back(&map_sortables);

        registry_list.push_back(&repairable_tiles);
        registry_list.push_back(&npcs);

        registry_list.push_back(&repairable_structures);
        registry_list.push_back(&chests);
        registry_list.push_back(&reusables);
        registry_list.push_back(&water_sources);

        registry_list.push_back(&iframes);
    }

    void clear_all_components();
    void list_all_components();
    void list_all_components_of(Entity e);
    void remove_all_components_of(Entity e);
    std::vector<ContainerInterface*> get_all_components();
};

extern ECSRegistry registry;
