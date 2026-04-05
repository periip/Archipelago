#include "base_puzzle_system.hpp"
#include "core/ecs/components.hpp"

class MoonPuzzleSystem final : public BasePuzzleSystem<MoonPuzzleSystem, MoonPuzzleController> {
    friend class Singleton<MoonPuzzleSystem>;

    const int PUZZLE_STAGES = 6;
    const float PUZZLE_RADIUS = 80.f;
    const int AMBUSH_SPAWN_AMOUNT = 10;
    const float SPAWN_RATE = 350;
    const float ENEMY_LIFESPAN = 27300.f;  // the moon's orbital period is ~27.3 days
    bool ambush_music_initialized = false;

    const std::vector<vec2> BLOCK_POSITIONS = {vec2(cos(radians(-30.f)), sin(radians(-30.f))) * PUZZLE_RADIUS,
                                               vec2(cos(radians(42.f)), sin(radians(42.f))) * PUZZLE_RADIUS,
                                               vec2(cos(radians(114.f)), sin(radians(114.f))) * PUZZLE_RADIUS,
                                               vec2(cos(radians(186.f)), sin(radians(186.f))) * PUZZLE_RADIUS,
                                               vec2(cos(radians(258.f)), sin(radians(258.f))) * PUZZLE_RADIUS};

    const std::vector<CreatureType> SPAWN_POOL{"SKELETON"};

    void spawn_nearby(vec2 loc, MoonPuzzleController& controller, bool limited = false);
    void check_button(float dt, const Entity& controller_entity, MoonPuzzleController& controller,
                      const Entity& button_entity, const MoonPuzzleBlock& button);
    int check_objectives(MoonPuzzleController& controller);

    void update_sprites(bool alternate, MoonPuzzleController& controller);

public:
    MoonPuzzleSystem();

    void initialize(int a_priority) override;
    void handle_controller(float dt, const Entity& entity, MoonPuzzleController& controller) override;
    Entity create_puzzle(const vec2& position);
    void reset(const Entity& entity, MoonPuzzleController& controller) override;
    std::string get_system_name() override;
};
