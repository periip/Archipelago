#include "base_puzzle_system.hpp"
#include "core/ecs/components.hpp"

class MoonPuzzleSystem final : public BasePuzzleSystem<MoonPuzzleSystem, MoonPuzzleController> {
    friend class Singleton<MoonPuzzleSystem>;

    const int PUZZLE_STAGES = 6;
    const float PUZZLE_RADIUS = 96.f;
    const int AMBUSH_SPAWN_AMOUNT = 10;

    const std::vector<vec2> BLOCK_POSITIONS = {vec2(cos(radians(0.f)), sin(radians(0.f))) * PUZZLE_RADIUS,
                                               vec2(cos(radians(72.f)), sin(radians(72.f))) * PUZZLE_RADIUS,
                                               vec2(cos(radians(144.f)), sin(radians(144.f))) * PUZZLE_RADIUS,
                                               vec2(cos(radians(216.f)), sin(radians(216.f))) * PUZZLE_RADIUS,
                                               vec2(cos(radians(288.f)), sin(radians(288.f))) * PUZZLE_RADIUS};

    const std::vector<CreatureType> SPAWN_POOL{"SKELETON"};

    void spawn_nearby(vec2 loc, MoonPuzzleController& controller);
    void check_button(float dt, const Entity& controller_entity, MoonPuzzleController& controller,
                      const Entity& button_entity, const MoonPuzzleBlock& button);
    int check_objectives(MoonPuzzleController& controller);

    void update_sprites(bool alternate, const Entity& controller_entity, MoonPuzzleController& controller);

public:
    MoonPuzzleSystem();

    void initialize(int a_priority) override;
    void handle_controller(float dt, const Entity& entity, MoonPuzzleController& controller) override;
    Entity create_puzzle(vec2 puzzle_loc);
    std::string get_system_name() override;
};
