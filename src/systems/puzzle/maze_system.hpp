#include "base_puzzle_system.hpp"
#include "core/ecs/components.hpp"

class MazeSystem final : public BasePuzzleSystem<MazeSystem, MazeController> {
    friend class Singleton<MazeSystem>;

    const std::vector<vec2> DIR_OFFSETS = {vec2(0, 1), vec2(1, 0), vec2(0, -1), vec2(-1, 0)};

    vec2 tile_unit;

    Maze generate_maze_states(Maze maze, MazeController& mc);

    bool close_vector(const vec2& a, const vec2& b);

    int relative_dir(const vec2& a, const vec2& b);

    std::vector<vec2> find_neighbors(const Maze& maze, const vec2& pos, const bool open = false);

    std::vector<vec2> get_tiles_without_dir(const Maze& maze, const vec2& dir);

    bool can_remove(const Maze& maze, const vec2& pos);

    void check_goal(const Entity& controller_entity, MazeController& maze_controller, const Entity& goal_entity);

    void spawn_in_open(const MazeController& controller);

    void despawn_enemies(const MazeController& controller);

public:
    MazeSystem();

    void initialize(int a_priority) override;

    void handle_controller(float dt, const Entity& entity, MazeController& controller) override;

    Entity create_puzzle(Maze maze, const std::string& maze_name);

    void reset(const Entity& entity, MazeController& controller) override;

    std::string get_system_name() override;
};
