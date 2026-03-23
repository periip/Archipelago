#pragma once

#include <vector>

#include "core/base_system.hpp"
#include "game_system.hpp"

class MainPuzzleSystem final : public GameSystem<MainPuzzleSystem> {
    std::vector<BaseSystem*> puzzle_systems;
    int completed_puzzles = 0;

public:
    void initialize(int a_priority) override;
    void step(float dt) override;
    void register_puzzle_system(BaseSystem* puzzle_system);
    int get_completed_puzzles() const;
    std::string get_system_name() override;
};
