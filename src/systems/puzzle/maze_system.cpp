#include "maze_system.hpp"

#include "core/map.hpp"
#include "systems/cleanup_system.hpp"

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
    const vec2 start_pos = start_bound_edge.at(Randomizer::get_random_int(0, start_bound_edge.size() - 1));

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
                        maze.tile_state[exit] = false;

                        Entity goal_entity = Entity();
                        registry.transforms.emplace(goal_entity, exit, 0.f, vec2(1.f));
                        registry.maze_blocks.emplace(goal_entity);
                        registry.saveables.emplace(goal_entity);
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
                if (open && !t_state) {
                    neighbors.push_back(t_pos);
                } else if (!open) {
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

// does nothing for now
void MazeSystem::handle_controller(float dt, const Entity& entity, MazeController& controller) {}

Entity MazeSystem::create_puzzle(Maze maze) {
    // auto controller_entity = Entity();
    // auto& controller = controllers->emplace(controller_entity, 1, PUZZLE_STAGES, AMBUSH_SPAWN_AMOUNT, SPAWN_RATE);

    // auto& controller_transform = registry.transforms.emplace(controller_entity, position, 0.f, vec2(1.f));
    // registry.proximities.insert(controller_entity, {PUZZLE_RADIUS * 2.f});
    // registry.saveables.emplace(controller_entity);

    // auto block_positions = BLOCK_POSITIONS;
    // Randomizer::get_instance()->shuffle(block_positions);

    ////// Construct the pillars
    // for (size_t i = 0; i < BLOCK_POSITIONS.size(); i++) {
    //     auto block_entity = Entity();
    //     registry.moon_puzzle_blocks.emplace(block_entity, i + 1);
    //     registry.transforms.emplace(block_entity, block_entity, controller_entity, block_positions[i], 0.f,
    //     vec2(1.5f),
    //                                 controller_transform);
    //     Sprite& block_sprite = registry.sprites.insert(
    //         block_entity,
    //         SpriteHandler::create_sprite("structures/moon_puzzle_block", LayerType::GROUND_OBJECTS,
    //         Anchors::CENTER));
    //     SpriteHandler::set_frame_of_sprite(block_sprite, static_cast<int>(i));
    //     registry.proximities.insert(block_entity, {TILE_SIZE * 2.f});
    //     registry.saveables.emplace(block_entity);

    //    registry.colliders.insert(block_entity, {{1.5f, 1.5f, 3.f, 3.f}, {}});
    //    controller.children.push_back(block_entity);
    //}

    // const Entity indicator_entity = Entity();
    // controller.indicators.push_back(indicator_entity);
    // registry.transforms.emplace(indicator_entity, indicator_entity, controller_entity, vec2(0.f), 0.f, vec2(3.f),
    //                             controller_transform);
    // registry.sprites.insert(indicator_entity, SpriteHandler::create_sprite("structures/moon_puzzle_center",
    //                                                                        LayerType::GROUND_OBJECTS,
    //                                                                        Anchors::CENTER));
    // registry.saveables.emplace(indicator_entity);

    // return controller_entity;
    auto controller_entity = Entity();
    auto& controller = controllers->emplace(controller_entity);
    registry.saveables.emplace(controller_entity);

    const Maze& gen_maze = generate_maze_states(maze, controller);
    std::vector<Entity> walls = {};

    for (const auto& [pos, state] : gen_maze.tile_state) {
        Entity wall_entity = Entity();
        registry.transforms.emplace(wall_entity, pos, 0.f, vec2(1.f));
        registry.saveables.emplace(wall_entity);
        if (state) {
            registry.colliders.insert(wall_entity, Collider{{}, {}});
            registry.sprites.insert(wall_entity,
                                    SpriteHandler::create_sprite("error", LayerType::GROUND_OBJECTS, Anchors::CENTER));
        } else {
            registry.sprites.insert(wall_entity, SpriteHandler::create_sprite(
                                                     "items/seashell", LayerType::GROUND_OBJECTS, Anchors::CENTER));
        }
        walls.push_back(wall_entity);
    }
    controller.walls = walls;

    return controller_entity;
}

void MazeSystem::reset(const Entity& entity, MazeController& controller) {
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
