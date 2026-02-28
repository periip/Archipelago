#include "base_puzzle_system.hpp"
#include "core/ecs/components.hpp"

class MusicMemoryPuzzleSystem final : public BasePuzzleSystem<MusicMemoryPuzzleSystem, MusicMemoryController> {
    friend class Singleton<MusicMemoryPuzzleSystem>;

    const float PLAY_SOUND_COOLDOWN = 1000.f;
    const float PLAY_SOUND_INITIAL_DELAY = 1000.f;
    const int MEMORY_LENGTH = 6;
    const std::vector<vec2> BLOCK_POSITIONS = {vec2(4.f, 9.f),    vec2(-4.f, 9.f), vec2(-12.f, 5.f),
                                               vec2(-12.f, -5.f), vec2(4.f, -9.f), vec2(-4.f, -9.f)};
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
