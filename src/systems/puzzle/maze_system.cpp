#include "maze_system.hpp"

#include <core/world_init.hpp>

#include "core/map.hpp"
#include "core/player.hpp"
#include "core/sound_engine.hpp"
#include "render/utilities.hpp"
#include "systems/cleanup_system.hpp"
#include "systems/creatures/creatures_system.hpp"

void MazeSystem::despawn_enemies(const MazeController& controller) {
    registry.objective_targets.for_each([&](const Entity& entity, const ObjectiveTarget& objective) {
        if (controller.controller_id == objective.controller_id) {
            CleanupSystem::get_instance()->to_remove.emplace(entity);
        }
    });
}

void MazeSystem::spawn_in_open(const MazeController& controller) {
    std::vector<Entity> open_walls = {};
    open_walls.reserve(controller.walls.size());
    for (const Entity& wall_e : controller.walls) {
        if (!registry.colliders.has(wall_e)) {
            open_walls.push_back(wall_e);
        }
    }

    std::vector<Entity> selected_walls = {};
    selected_walls.reserve(controller.enemy_count + 1);

    if (open_walls.size() < 1) {
        return;
    }

    for (int i = 0; i <= controller.enemy_count; i++) {
        const Entity& wall_e = open_walls.at(Randomizer::get_random_int(0, static_cast<int>(open_walls.size()) - 1));
        const vec2& pos = registry.static_transforms.get(wall_e).model_matrix[2];
        if (distance2(pos, g_player.transform().position) >
                CreatureSystem::get_instance()->MIN_DISTANCE_FROM_PLAYER_SQ &&
            find(selected_walls.begin(), selected_walls.end(), wall_e) == selected_walls.end()) {
            selected_walls.push_back(wall_e);
        }
    }

    for (const Entity& wall_e : selected_walls) {
        const vec2& pos = registry.static_transforms.get(wall_e).model_matrix[2];
        const Entity& creature_e = CreatureSystem::get_instance()->spawn_creature(pos, controller.enemy_type);
        registry.objective_targets.emplace(creature_e, controller.controller_id);
        logger.info("Spawned a %s", controller.enemy_type);
    }

    logger.info("size of objectives: %d", registry.objective_targets.size());
}

MazeSystem::MazeSystem() {
    initialize(0);
}

void MazeSystem::initialize(int a_priority) {
    BasePuzzleSystem::initialize(a_priority, &registry.maze_controllers);
    logger = Logger("MazeSystem", LoggerCategory::Puzzle);
    tile_unit = vec2(Map::get_instance()->get_tile_width(), Map::get_instance()->get_tile_height());
}

Maze MazeSystem::generate_maze_states(Maze maze, MazeController& mc) {
    const std::vector<vec2> start_bound_edge = get_tiles_without_dir(maze, DIR_OFFSETS.at(maze.entrance_dir));
    const vec2 start_pos =
        start_bound_edge.at(Randomizer::get_random_int(0, static_cast<int>(start_bound_edge.size() - 1)));

    std::vector<vec2> to_look_at = {};
    std::vector<vec2> neighbors = find_neighbors(maze, start_pos);

    to_look_at.insert(to_look_at.end(), neighbors.begin(), neighbors.end());

    maze.tile_state[start_pos] = false;

    while (to_look_at.size() > 0) {
        Randomizer::shuffle(to_look_at);
        const vec2 candidate = to_look_at.back();
        if (maze.tile_state[candidate] && can_remove(maze, candidate)) {
            neighbors = find_neighbors(maze, candidate);
            maze.tile_state[candidate] = false;
            std::vector<vec2> considered_neighbors = {};

            for (const vec2& n : neighbors) {
                for (const vec2& n_n : find_neighbors(maze, n)) {
                    if (relative_dir(candidate, n) == relative_dir(candidate, n_n)) {
                        maze.tile_state[n] = false;
                        considered_neighbors.push_back(n_n);
                    }
                }
            }

            to_look_at.insert(to_look_at.end(), considered_neighbors.begin(), considered_neighbors.end());
        }
        to_look_at.pop_back();
    }

    // clean up dead ends
    std::vector<vec2> to_fill = {};
    for (const auto& [pos, state] : maze.tile_state) {
        if (find_neighbors(maze, pos, true).size() <= 1 && !state && !close_vector(start_pos, pos)) {
            to_fill.push_back(pos);
        }
    }
    for (const vec2& pos : to_fill) {
        maze.tile_state[pos] = true;
    }

    // find all remaining 'dead-ends' and attempt to bridge forwards
    std::vector<vec2> dead_ends = {};
    for (const auto& [pos, state] : maze.tile_state) {
        if (find_neighbors(maze, pos, true).size() <= 1 && !state && !close_vector(start_pos, pos)) {
            dead_ends.push_back(pos);
        }
    }

    for (const vec2& pos : dead_ends) {
        neighbors = find_neighbors(maze, pos);

        for (const vec2& n : neighbors) {
            for (const vec2& n_n : find_neighbors(maze, n)) {
                if (relative_dir(pos, n) == relative_dir(pos, n_n) && can_remove(maze, n_n) && maze.tile_state[n_n]) {
                    maze.tile_state[n] = false;
                    maze.tile_state[n_n] = false;
                }
            }
        }
    }

    // try to create an exit
    const std::vector<vec2> exit_bound_edge = get_tiles_without_dir(maze, DIR_OFFSETS.at(maze.exit_dir));
    const int inverse_dir = (maze.exit_dir + 2) % 4;
    for (const vec2& exit : exit_bound_edge) {
        neighbors = find_neighbors(maze, exit);
        for (const vec2& n : neighbors) {
            if (relative_dir(exit, n) == inverse_dir) {
                for (const vec2& n_n : find_neighbors(maze, n)) {
                    if (inverse_dir == relative_dir(n, n_n) && !maze.tile_state[n_n]) {
                        maze.tile_state[n] = false;

                        const Entity goal_entity = Entity();
                        const auto& t = registry.transforms.emplace(goal_entity, n + vec2(0.f, 8.f), 0.f, vec2(1.f));
                        registry.static_transforms.insert(goal_entity, {to_optimized_model_matrix(t)});
                        mc.children = {goal_entity};

                        return maze;
                    }
                }
            }
        }
    }

    // couldn't find an exit, retry
    for (const auto& [pos, state] : maze.tile_state) {
        if (!state) {
            maze.tile_state[pos] = true;
        }
    }

    return generate_maze_states(maze, mc);
}

bool MazeSystem::close_vector(const vec2& a, const vec2& b) {
    return abs(a.x - b.x) < 0.1f && abs(a.y - b.y) < 0.1f;
}

int MazeSystem::relative_dir(const vec2& a, const vec2& b) {
    if (a.x > b.x && abs(a.y - b.y) < 0.1) {
        return 3;
    }
    if (a.x < b.x && abs(a.y - b.y) < 0.1) {
        return 1;
    }
    if (a.y < b.y && abs(a.x - b.x) < 0.1) {
        return 0;
    }
    if (a.y > b.y && abs(a.x - b.x) < 0.1) {
        return 2;
    }
    return -1;
}

std::vector<vec2> MazeSystem::find_neighbors(const Maze& maze, const vec2& pos, const bool open) {
    std::vector<vec2> neighbors = {};

    const std::vector<vec2> dirs_to_check = DIR_OFFSETS;

    for (const vec2 dir : dirs_to_check) {
        const vec2 offset = vec2(tile_unit.x * dir.x, tile_unit.y * dir.y);
        const vec2 new_pos = pos + offset;
        for (const auto& [t_pos, t_state] : maze.tile_state) {
            if (close_vector(new_pos, t_pos)) {
                if ((open && !t_state) || !open) {
                    neighbors.push_back(t_pos);
                }
            }
        }
    }

    return neighbors;
}

std::vector<vec2> MazeSystem::get_tiles_without_dir(const Maze& maze, const vec2& dir) {
    std::vector<vec2> boundary_tiles = {};

    for (const auto& [pos, state] : maze.tile_state) {
        const vec2 offset = vec2(tile_unit.x * dir.x, tile_unit.y * dir.y);
        const vec2 new_pos = pos + offset;
        bool found = false;
        for (const auto& [t_pos, t_state] : maze.tile_state) {
            if (close_vector(new_pos, t_pos)) {
                found = true;
            }
        }
        if (!found && find_neighbors(maze, pos).size() > 2) {
            boundary_tiles.push_back(pos);
        }
    }

    return boundary_tiles;
}

bool MazeSystem::can_remove(const Maze& maze, const vec2& pos) {
    return (find_neighbors(maze, pos).size() == DIR_OFFSETS.size() && find_neighbors(maze, pos, true).size() < 2);
}

void MazeSystem::check_goal(const Entity& controller_entity, MazeController& maze_controller,
                            const Entity& goal_entity) {
    if (registry.interacteds.has(goal_entity)) {
        registry.interacteds.remove(goal_entity);
        disable_interactions(maze_controller);

        logger.debug("Cleared the maze %s", maze_controller.maze_name);

        // finish the puzzle first
        maze_controller.completed = true;
        registry.finished_puzzles.emplace(controller_entity);
        Sprite& goal_sp = registry.sprites.get(goal_entity);
        SpriteHandler::set_frame_of_sprite(goal_sp, 1);
        SoundEngine::get_instance()->play_sound("world/maze_complete", 0.75f);
        // i am going to assume that the player completes the puzzle *within* the maze
        g_player.is_in_region[maze_controller.maze_name] = false;

        for (const Entity& wall_entity : maze_controller.walls) {
            if (registry.colliders.has(wall_entity)) {
                registry.colliders.remove(wall_entity);
                Sprite& sp = registry.sprites.get(wall_entity);
                SpriteHandler::set_channel_of_sprite(sp, 1);
                sp.layer = LayerType::BACKGROUND;
            }
        }

        despawn_enemies(maze_controller);

        // Add the drops for the maze
        create_puzzle_note_in_sequence(registry.transforms.get(goal_entity).position + vec2(-8.f, TILE_SIZE));
        create_ground_item("GLOWING_DUST", registry.transforms.get(goal_entity).position + vec2(8.f, 8.f),
                           "glowing_dust", 1, 1.5f);
    }
}

void MazeSystem::handle_controller(float /*dt*/, const Entity& entity, MazeController& controller) {
    if (registry.finished_puzzles.has(entity)) {
        return;
    }

    if (!controller.is_activated && Map::get_instance()->in_maze(controller.maze_name)) {
        controller.is_activated = true;
        g_player.is_in_region[controller.maze_name] = true;
        spawn_in_open(controller);
        enable_interactions(controller);
    } else if (controller.is_activated && !Map::get_instance()->in_maze(controller.maze_name)) {
        controller.is_activated = false;
        despawn_enemies(controller);
        g_player.is_in_region[controller.maze_name] = false;
        disable_interactions(controller);
    }

    if (controller.is_activated) {
        for (const Entity& goal : controller.children) {
            check_goal(entity, controller, goal);
        }
    }
}

Entity MazeSystem::create_puzzle(Maze maze, const std::string& maze_name) {
    // return controller_entity;
    const auto controller_entity = Entity();
    auto& controller = controllers->emplace(controller_entity);
    controller.maze_name = maze_name;
    controller.enemy_count = maze.enemy_count;
    controller.enemy_type = maze.enemy_type;
    registry.saveables.emplace(controller_entity);

    const Maze& gen_maze = generate_maze_states(std::move(maze), controller);
    std::vector<Entity> walls = {};

    const auto highest_left = [&](const vec2& a, const vec2& b) {
        return (a.y > b.y || (abs(a.y - b.y) < 0.1 && a.x < b.x));
    };

    std::vector<vec2> wall_positions = {};
    wall_positions.reserve(gen_maze.tile_state.size());

    for (const auto& [pos, state] : gen_maze.tile_state) {
        wall_positions.push_back(pos);
    }

    std::sort(wall_positions.begin(), wall_positions.end(), highest_left);

    for (const vec2& pos : wall_positions) {
        const bool state = gen_maze.tile_state.at(pos);
        const Entity wall_entity = Entity();
        const auto& t = registry.transforms.emplace(wall_entity, pos, 0.f, vec2(1.f));
        registry.static_transforms.insert(wall_entity, {to_optimized_model_matrix(t)});
        registry.saveables.emplace(wall_entity);
        Sprite& sp = registry.sprites.insert(
            wall_entity,
            SpriteHandler::create_sprite("structures/desert_maze_walls", LayerType::OBJECTS, Anchors::CENTER));
        SpriteHandler::set_frame_of_sprite(sp, Randomizer::get_random_int(0, 2));
        if (state) {
            registry.colliders.insert(wall_entity, Collider{{}, {}});
        } else {
            SpriteHandler::set_channel_of_sprite(sp, 1);
            sp.layer = LayerType::BACKGROUND;
        }

        walls.push_back(wall_entity);
    }

    controller.walls = walls;

    const Entity& goal = controller.children.front();
    registry.sprites.insert(goal,
                            SpriteHandler::create_sprite("structures/maze_altar", LayerType::OBJECTS, Anchors::BOTTOM));
    registry.maze_blocks.emplace(goal);
    registry.proximities.insert(goal, {TILE_SIZE});
    registry.colliders.insert(goal, {{HITBOX_HEIGHT, HITBOX_HEIGHT, HITBOX_WIDTH, HITBOX_WIDTH, vec2(0.f, -8.f)}, {}});
    registry.saveables.emplace(goal);

    return controller_entity;
}

void MazeSystem::reset(const Entity& entity, MazeController& controller) {
    despawn_enemies(controller);
    for (const auto& goal : controller.children) {
        CleanupSystem::get_instance()->to_remove.emplace(goal);
    }
    for (const auto& wall : controller.walls) {
        CleanupSystem::get_instance()->to_remove.emplace(wall);
    }
    CleanupSystem::get_instance()->to_remove.emplace(entity);
}

std::string MazeSystem::get_system_name() {
    return "MazeSystem";
}
