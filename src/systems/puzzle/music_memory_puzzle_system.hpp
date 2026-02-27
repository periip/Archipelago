#include "base_puzzle_system.hpp"
#include "core/ecs/components.hpp"

class MusicMemoryPuzzleSystem final
    : public BasePuzzleSystem<MusicMemoryPuzzleSystem, MusicMemoryController, MusicMemoryBlock> {
    const float PLAY_SOUND_COOLDOWN = 1000.f;
    const float PLAY_SOUND_INITIAL_DELAY = 1000.f;
    const int MEMORY_LENGTH = 6;
    const std::vector<vec2> BLOCK_POSITIONS = {vec2(2.f, 4.f),  vec2(-2.f, 4.f), vec2(4.f, 2.f),
                                               vec2(4.f, -2.f), vec2(2.f, -4.f), vec2(-2.f, -4.f)};

    void handle_puzzle_block(float dt, MusicMemoryController& controller, const Entity& entity,
                             MusicMemoryBlock& puzzle_block) override;
    void handle_play_sound_sequence(float dt, MusicMemoryController& controller);

public:
    void initialize(int a_priority) override;
    void handle_controller(float dt, const Entity& entity, MusicMemoryController& controller) override;
    Entity create_puzzle(const vec3& position) override;
    std::string get_system_name() override;
};
