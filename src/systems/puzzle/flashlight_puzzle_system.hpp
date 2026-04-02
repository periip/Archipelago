#include "base_puzzle_system.hpp"
#include "core/ecs/components.hpp"

class FlashlightPuzzleSystem final : public BasePuzzleSystem<FlashlightPuzzleSystem, FlashlightController> {
    friend class Singleton<FlashlightPuzzleSystem>;

    const int NUM_CHESTS = 8;
    const int PUZZLE_RADIUS = 64.f;

    FlashlightPuzzleSystem();

public:
    void initialize(int a_priority) override;
    void handle_controller(float dt, const Entity& entity, FlashlightController& controller) override;
    Entity create_puzzle(const vec2& position);
    void reset(const Entity& entity, FlashlightController& controller) override;
    std::string get_system_name() override;
    bool is_puzzle_completed();
};
