#include "base_puzzle_system.hpp"
#include "core/ecs/components.hpp"

class MusicMemoryPuzzleSystem final : public BasePuzzleSystem<MusicMemoryPuzzleSystem, MusicMemoryController> {
    friend class Singleton<MusicMemoryPuzzleSystem>;

    const float PLAY_SOUND_COOLDOWN = 1000.f;
    const float PLAY_SOUND_INITIAL_DELAY = 1000.f;
    const int MEMORY_LENGTH = 6;
    const float PUZZLE_RADIUS = 50.f;
    const std::vector<vec2> BLOCK_POSITIONS = {vec2(cos(radians(90.f)), sin(radians(90.f))) * PUZZLE_RADIUS,
                                               vec2(cos(radians(162.f)), sin(radians(162.f))) * PUZZLE_RADIUS,
                                               vec2(cos(radians(234.f)), sin(radians(234.f))) * PUZZLE_RADIUS,
                                               vec2(cos(radians(306.f)), sin(radians(306.f))) * PUZZLE_RADIUS,
                                               vec2(cos(radians(18.f)), sin(radians(18.f))) * PUZZLE_RADIUS};
    const std::vector<vec3> BLOCK_COLORS = {vec3(0.9f, 0.5f, 0.5f), vec3(0.5f, 0.9f, 0.5f), vec3(0.5f, 0.5f, 0.9f),
                                            vec3(0.9f, 0.9f, 0.5f), vec3(0.9f, 0.5f, 0.9f)};

    void handle_puzzle_block(float dt, const Entity& controller_entity, MusicMemoryController& controller,
                             const Entity& entity, MusicMemoryBlock& puzzle_block);
    void handle_play_sound_sequence(float dt, MusicMemoryController& controller);
    void trigger_puzzle_block(const Entity& entity, const MusicMemoryBlock& block);
    void reset_sequence(MusicMemoryController& controller);
    void sync_altar_progress(const MusicMemoryController& controller);

    MusicMemoryPuzzleSystem();

public:
    void initialize(int a_priority) override;
    void handle_controller(float dt, const Entity& entity, MusicMemoryController& controller) override;
    Entity create_puzzle(const vec2& position);
    void reset(const Entity& entity, MusicMemoryController& controller) override;
    std::string get_system_name() override;
    bool is_puzzle_completed();
};
