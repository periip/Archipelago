#include "base_puzzle_system.hpp"
#include "core/ecs/components.hpp"

class MusicMemoryPuzzleSystem final : public BasePuzzleSystem<MusicMemoryPuzzleSystem, MusicMemoryController> {
    friend class Singleton<MusicMemoryPuzzleSystem>;

    const float PLAY_SOUND_COOLDOWN = 1000.f;
    const float PLAY_SOUND_INITIAL_DELAY = 1000.f;
    const int MEMORY_LENGTH = 7;
    const float PUZZLE_RADIUS = 50.f;
    const std::vector<vec2> BLOCK_POSITIONS = {vec2(cos(radians(0.f)), sin(radians(0.f))) * PUZZLE_RADIUS,
                                               vec2(cos(radians(60.f)), sin(radians(60.f))) * PUZZLE_RADIUS,
                                               vec2(cos(radians(120.f)), sin(radians(120.f))) * PUZZLE_RADIUS,
                                               vec2(cos(radians(180.f)), sin(radians(180.f))) * PUZZLE_RADIUS,
                                               vec2(cos(radians(240.f)), sin(radians(240.f))) * PUZZLE_RADIUS,
                                               vec2(cos(radians(300.f)), sin(radians(300.f))) * PUZZLE_RADIUS};
    const std::vector<vec3> BLOCK_COLORS = {vec3(0.9f, 0.5f, 0.5f), vec3(0.5f, 0.9f, 0.5f), vec3(0.5f, 0.5f, 0.9f),
                                            vec3(0.9f, 0.9f, 0.5f), vec3(0.9f, 0.5f, 0.9f), vec3(0.5f, 0.9f, 0.9f)};

    void handle_puzzle_block(float dt, MusicMemoryController& controller, const Entity& entity,
                             MusicMemoryBlock& puzzle_block);
    void handle_play_sound_sequence(float dt, MusicMemoryController& controller);
    void trigger_puzzle_block(const Entity& entity, const MusicMemoryBlock& block);

    MusicMemoryPuzzleSystem();

public:
    void initialize(int a_priority) override;
    void handle_controller(float dt, const Entity& entity, MusicMemoryController& controller) override;
    Entity create_puzzle(const vec2& position);
    std::string get_system_name() override;
};
